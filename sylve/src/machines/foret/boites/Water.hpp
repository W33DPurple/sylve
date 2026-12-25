// FORÊT — WATER: bubbles, drops, a stream (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// Water is silent: what sounds is the air it shuts in. Sources [WATER] (ref/moteurs/water/SOURCES.md): a bubble of
// radius r rings at f = 3 / r (Minnaert, 1933); it loses what it radiates and what it heats (the two dampings of
// Moss and others, 2009, after Leighton); near the surface its pitch climbs, f (1 + xi beta t), xi near 0.1 (van den Doel,
// 2005); its strength goes with r. (est.): how many bubbles, when, their sizes, the slap of the impact, the tub,
// and the long life given to the big ones (a kick needs it).
//   SIZES   how far the bubbles are from one another;  RISE   xi, how the pitch climbs;
//   SPLASH  the skin of the water that breaks;         DEPTH  from the surface to under it.
#define WTR_NOMS ("TUNE", "DECAY", "SIZES", "RISE", "SPLASH", "DEPTH", "", "", "", "")
#define BOITE_WATER(X) \
	X(WTR_KICK, "WT PLUNG", V_KICK, 55.f, 18.f, 1.f, WTR_NOMS, \
	  (0.5f, 0.5f, 0.35f, 0.2f, 0.4f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "WATER PLUNGE (a stone goes in, the hole shuts; press = SIZES)") \
	X(WTR_HAND, "WT HAND", V_CONGA, 123.4708f, 24.f, 1.f, WTR_NOMS, \
	  (0.5f, 0.5f, 0.3f, 0.35f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "WATER DRUM (cupped hands on the river; press = SIZES)") \
	X(WTR_GLUG, "WT GLUG", V_TOM, 185.f, 24.f, 1.f, WTR_NOMS, \
	  (0.5f, 0.5f, 0.45f, 0.4f, 0.2f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f), "WATER GLUG (a bottle that empties; press = SIZES)") \
	X(WTR_DROP, "WT DROP", V_TONAL, 1174.659f, 24.f, 1.f, WTR_NOMS, \
	  (0.5f, 0.5f, 0.3f, 0.45f, 0.3f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "WATER DROP (the tick, then the bubble; press = SIZES)") \
	X(WTR_SPL, "WT SPLSH", V_SNARE, 0.f, 0.f, 1.f, WTR_NOMS, \
	  (0.5f, 0.5f, 0.5f, 0.25f, 0.6f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "WATER SPLASH (press = SIZES)") \
	X(WTR_POUR, "WT POUR", V_OH, 0.f, 0.f, 1.f, WTR_NOMS, \
	  (0.5f, 0.5f, 0.45f, 0.3f, 0.35f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "WATER STREAM (press = SIZES)") \
	X(WTR_FIZZ, "WT FIZZ", V_CH, 0.f, 0.f, 1.f, WTR_NOMS, \
	  (0.5f, 0.45f, 0.45f, 0.45f, 0.2f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "WATER FIZZ (tiny bubbles that burst; press = SIZES)")
#ifdef BOITES_CORPS
	void startWater() {
		e[0] = e[1] = 1.f;
		pos = 0;  // the bubbles so far
		next = 1;
		for (float& x : g)
			x = 1.f;
	}
	/// A bubble of `ratio` times the pitch of the voice.
	void bubble(int i, float ratio, float x) {
		g[i] = ratio;
		ring(i, w[0] * ratio, waterDies(i), x);
	}
	/// Its time to -60 dB, seconds: heat and sound, 1 / s; the big ones are kept alive.
	float waterDies(int i) const {
		const float f = w[0] * g[i];
		const float beta = 0.0437f * f + 0.00149f * f * std::sqrt(f);
		const float t = 6.9077553f / beta * w[1];
		return t > w[2] ? w[2] : t;
	}
	void tickWater() {
		static const float len[7] = {0.5f, 0.34f, 0.15f, 0.12f, 0.3f, 0.42f, 0.17f};
		static const float mid[7] = {0.f, 0.f, 0.f, 0.f, 780.f, 1500.f, 3700.f};
		const int v = kind - WTR_KICK;
		const bool one = v <= 3;
		w[1] = expo(0.3f, 3.5f, p[1]);
		w[2] = len[v] * expo(0.25f, 4.f, p[1]);
		w[0] = one ? hz : mid[v] * tuneBy(24.f);
		const float xi = 0.5f * p[3];
		for (int i = 0; i < 8; i++) {
			if (m[i].power() < 1e-12f)
				continue;
			const float t60 = waterDies(i);
			if (xi > 0.f && w[0] * g[i] < 14000.f)
				g[i] *= 1.f + xi * 6.9077553f / t60 * kTick * dt;
			m[i].tune(w[0] * g[i], t60, sr);
		}
		k[0] = one ? 0.f : fall(w[2]);
		k[1] = fall((v == 0 ? 0.05f : v == 1 ? 0.035f : v == 4 ? 0.22f : v == 5 ? 0.02f : 0.018f) * (one ? 1.f : expo(0.4f, 2.5f, p[1])));
		f[0].set((v == 0 ? 1100.f : v == 1 ? 1700.f : v == 4 ? 2600.f : v == 3 ? 6000.f : 3600.f) * (one ? 1.f : tuneBy(12.f)), 0.7f, sr);
		// Under the water the top goes and the tub answers.
		f[1].set(expo(16000.f, 420.f, p[5]) + (one ? 2.f * hz : 0.f), 0.7f, sr);
		f[2].set(330.f * (one ? 1.f : tuneBy(12.f)), 3.f, sr);
	}
	float runWater() {
		const int v = kind - WTR_KICK;
		const float n = white(), amp = 0.3f + 0.7f * vel, wide = p[2];
		if (due()) {
			switch (v) {
				case 0: case 1:
					if (pos == 0)
						bubble(0, 1.f, 1.f);
					else
						bubble(1 + pos % 7, std::exp2(1.f + 3.4f * wide * u01()), 0.5f * std::sqrt(wide) / static_cast<float>(pos));
					next = pos < static_cast<int>(6.99f * wide) ? secs(0.018f + 0.075f * u01()) : 0;
					break;
				case 2: {
					// Each gulp: a little higher or lower than the one before, closer to it.
					const int gulps = 1 + static_cast<int>(4.99f * p[4] + 1.f);
					bubble(pos % 8, pos == 0 ? 1.f : std::exp2(1.3f * wide * rnd.next()), pos == 0 ? 1.f : 0.85f);
					next = pos + 1 < gulps ? secs((0.052f + 0.05f * u01()) * expo(0.6f, 1.7f, p[1])) : 0;
					break;
				}
				case 3:
					if (pos == 0) {
						e[1] = 1.f;  // the tick of the drop on the skin; the bubble shuts later
						next = secs(0.011f);
					}
					else {
						bubble(pos - 1, pos == 1 ? 1.f : std::exp2(0.35f + 1.6f * wide * u01()), pos == 1 ? 1.f : 0.6f * std::sqrt(wide));
						next = pos < 1 + static_cast<int>(3.99f * wide) ? secs(0.03f + 0.05f * u01()) : 0;
					}
					break;
				default: {
					// RISE again: the vessel fills, or the glass goes flat, and every bubble is born higher.
					const float r = std::exp2((v == 6 ? 0.9f : 1.7f) * (0.15f + wide) * rnd.next() + (v == 6 ? 1.6f : 0.8f) * p[3] * (1.f - e[0]));
					bubble(pos % 8, r, (v == 6 ? 0.9f : 0.62f) / std::sqrt(r) * e[0] * (0.4f + 0.6f * u01()));
					const float each = v == 4 ? 0.0011f : v == 5 ? 0.0036f : 0.0052f;
					next = e[0] > 2e-3f ? secs(each * 2.f * u01()) : 0;
				}
			}
			pos++;
		}
		float y = rings();
		f[0].run(n);
		const float skin = p[4] * e[1];
		if (v == 5)
			y += 0.35f * p[4] * e[0] * (f[0].bp + 0.4f * f[0].hp);
		else if (v == 6)
			y += 0.9f * p[4] * (0.4f + p[4]) * e[0] * f[0].hp;
		else if (v != 2)
			y += (v == 4 ? 1.5f : v == 3 ? 1.f + 3.f * p[4] : 1.6f) * skin * (v == 3 ? f[0].bp : 0.75f * f[0].bp + 0.5f * f[0].lp);
		f[1].run(y);
		f[2].run(y);
		y = f[1].lp + 0.9f * p[5] * f[2].bp;
		e[0] *= k[0];
		e[1] *= k[1];
		hits = next > 0 ? 1 : 0;
		return amp * y;
	}
#endif
