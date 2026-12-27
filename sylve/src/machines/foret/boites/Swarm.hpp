// FORÊT — SWARM: seven oscillators that listen to one another (lot 2612). Read INSIDE boites::Voice (Boites.hpp).
// Sources [SWARM] (ref/moteurs/swarm/SOURCES.md): the Elektron Syntakt's SWARM machine, a fundamental and six oscillators round it, their detune, a
// noise that modulates them, three hidden LFOs that move them in pairs, a fundamental an octave or two under; and the model of
// Kuramoto (1975), which says when a crowd of oscillators falls into step: each is pulled towards the mean of all by a force K;
// over a threshold set by how far apart they are, they lock and one voice is heard. (est.): the spreads, the laws of the
// controls, the use as kick and snare.
//   SPREAD  how far apart they start;   LOCK  the pull towards the common phase: a swarm .. one voice;
//   NOISE   a noise on their pitches;   ANIM  the three slow movements;   GLIDE  how long until they meet.
#define BOITE_SWARM(X) \
	X(SWM_KICK, "SW KICK", V_KICK, 48.9994f, 18.f, 1.f, ("TUNE", "DECAY", "SPREAD", "GLIDE", "LOCK", "NOISE", "DRIVE", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.4f, 0.6f, 0.15f, 0.35f, 0.5f, 0.5f, 0.5f), "SWARM KICK (seven tones that meet; press = SPREAD)") \
	X(SWM_SNAR, "SW SNARE", V_SNARE, 185.f, 24.f, 1.f, ("TUNE", "DECAY", "NOISE", "SPREAD", "LOCK", "TONE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.65f, 0.5f, 0.3f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f), "SWARM SNARE (seven tones thrown about by a noise; press = NOISE)") \
	X(SWM_TOM, "SW TOM", V_TOM, 130.8128f, 24.f, 1.f, ("TUNE", "DECAY", "SPREAD", "GLIDE", "LOCK", "NOISE", "SHAPE", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.5f, 0.2f, 0.1f, 0.3f, 0.5f, 0.5f, 0.5f), "SWARM TOM (one tone that breaks into seven; press = SPREAD)") \
	X(SWM_STAB, "SW STAB", V_TONAL, 220.f, 24.f, 1.f, ("TUNE", "DECAY", "DETUNE", "TONE", "LOCK", "NOISE", "ANIM", "SUB", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.55f, 0.1f, 0.15f, 0.35f, 0.4f, 0.5f, 0.5f), "SWARM STAB (seven saws; press = DETUNE)") \
	X(SWM_BASS, "SW BASS", V_BASS, 55.f, 24.f, 1.f, ("TUNE", "DECAY", "DETUNE", "TONE", "LOCK", "DRIVE", "ANIM", "SUB", "", ""), \
	  (0.5f, 0.55f, 0.35f, 0.45f, 0.2f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "SWARM BASS (seven saws and their octave below; press = DETUNE)") \
	X(SWM_RISE, "SW RISE", V_FX, 146.8324f, 24.f, 1.f, ("TUNE", "DECAY", "SPREAD", "GLIDE", "LOCK", "CHORD", "TONE", "", "", ""), \
	  (0.5f, 0.6f, 0.7f, 0.6f, 0.3f, 0.4f, 0.6f, 0.5f, 0.5f, 0.5f), "SWARM RISE (scattered voices that end on one chord; press = SPREAD)")
#ifdef BOITES_CORPS
	// g[0..6]: the phases; w[0..6]: the steps they take; ph[0..2]: the slow movements; s[0]: the noise that moves them, slowed.
	void startSwarm() {
		e[0] = e[1] = 1.f;
		if (!again_)
			for (int i = 0; i < 7; i++)
				g[i] = 0.f;
		if (kind == SWM_RISE)  // each hit places them again
			for (int i = 0; i < 5; i++)
				s[i] = 0.f;
		s[1] = u01();
	}
	void tickSwarm() {
		static const float side[7] = {0.f, -1.f, 0.83f, -0.61f, 0.47f, -0.29f, 0.17f};    // round the first one
		static const float far1[7] = {0.f, 3.1f, 1.9f, 4.2f, 1.1f, 2.6f, 0.6f};           // over it (KICK), octaves
		static const float ends[7] = {1.f, 1.f, 1.4983f, 2.f, 2.3784f, 2.9966f, 4.f};     // RISE: root, fifth, minor third
		const int v = kind - SWM_KICK;
		static const float shortest[6] = {0.12f, 0.04f, 0.1f, 0.06f, 0.12f, 0.3f}, longest[6] = {2.2f, 1.2f, 2.4f, 3.f, 3.5f, 8.f};
		const float d = expo(shortest[v], longest[v], p[1]);
		k[0] = fall(d);
		k[1] = fall(v == 0 ? expo(0.03f, 1.3f, p[3]) : v == 2 ? expo(0.05f, 1.6f, p[3]) : v == 5 ? 1.6f * d * expo(0.12f, 1.f, p[3]) : v >= 3 ? 0.35f * d : 0.05f);
		if (v == 3 || v == 4)
			for (int i = 0; i < 3; i++)
				turn(i, kTick * (0.23f + 0.31f * i) * (1.f + 14.f * p[6] * p[6]));
		// What each would play alone, then the pull of the crowd (Kuramoto): K R sin(psi - phase).
		float c = 0.f, z = 0.f;
		for (int i = 0; i < 7; i++) {
			c += sine(g[i] + 0.25f);
			z += sine(g[i]);
		}
		c *= 1.f / 7.f;
		z *= 1.f / 7.f;
		const float lock = p[4];
		for (int i = 0; i < 7; i++) {
			float at = hz, oct = 0.f;
			switch (v) {
				case 0: oct = p[2] * 1.7f * far1[i] * e[1]; break;
				case 1: oct = 1.6f * p[3] * p[3] * side[i]; break;
				case 2: oct = 1.1f * p[2] * side[i] * (1.f - e[1]); break;
				case 3: case 4: oct = (v == 3 ? 0.075f : 0.06f) * p[2] * p[2] * side[i] * (i ? 1.f + 0.9f * p[6] * sine(ph[(i - 1) >> 1]) : 1.f); break;
				default: {
					// CHORD: one note; octaves; with the fifth; the minor chord.
					const int how = stepAt(4, p[5]);
					at = hz * (how == 0 ? 1.f : how == 1 ? (i & 1 ? 2.f : 1.f) : how == 2 && i == 4 ? 2.f : ends[i]);
					oct = 2.8f * p[2] * e[1] * sine(0.31f * i + s[1]) + 0.008f * (1.f - lock) * side[i];  // on a chord, LOCK is how close they end
				}
			}
			at *= fexp2(oct);
			const float pull = lock > 0.f ? (v == 3 ? expo(0.25f, 70.f, lock) : v == 4 ? expo(0.06f, 14.f, lock) : (v == 1 ? 2.f : 1.f) * expo(0.6f, 260.f, lock)) * (c * -sine(g[i]) + z * sine(g[i] + 0.25f)) : 0.f;
			at += v == 5 && p[5] >= 0.25f ? 0.f : pull;
			at = at < 0.f ? 0.f : (at > 0.42f * sr ? 0.42f * sr : at);
			w[i] = at * dt;
		}
		switch (v) {
			case 0: s[2] = expo(1.f, 9.f, p[6]); s[3] = 1.2f * p[5] * std::sqrt(p[5]); break;
			case 1: s[3] = 2.6f * p[2] * p[2]; f[0].set(expo(900.f, 13000.f, p[5]), 0.8f, sr); break;
			case 2: s[3] = 0.9f * p[5] * p[5]; break;
			case 3: s[3] = 0.5f * p[5] * p[5]; f[0].set(expo(1.4f, 34.f, p[3]) * hz * fexp2(1.8f * e[1]), 1.6f, sr); break;
			case 4: s[2] = expo(1.f, 12.f, p[5]); f[0].set(expo(1.4f, 60.f, p[3]) * hz * fexp2(1.2f * e[1]), 1.4f, sr); break;
			default: f[0].set(expo(2.f, 50.f, p[6]) * hz * fexp2(-2.f * e[1]), 0.9f, sr);
		}
	}
	float runSwarm() {
		const float hit = 0.35f + 0.65f * vel;
		const int v = kind - SWM_KICK;
		float y = 0.f, shake = 1.f;
		if (s[3] > 0.f && v != 4 && v != 5) {
			// The noise that moves them, a new value every 90 us: the same at every rate.
			ph[4] += 11000.f * dt;
			if (ph[4] >= 1.f) {
				ph[4] -= 1.f;
				s[0] = rnd.next();
			}
			shake = 1.f + s[3] * s[0] * (v == 0 ? e[1] + 0.12f : v == 2 ? 0.4f + e[1] : 1.f);
		}
		for (int i = 0; i < 7; i++) {
			const float d = i ? w[i] * shake : w[i];
			g[i] += d;
			g[i] -= std::floor(g[i]);
			const float a = std::fabs(d) < 1e-5f ? 1e-5f : (std::fabs(d) > 0.45f ? 0.45f : std::fabs(d));
			switch (v) {
				case 0: y += (i ? 0.13f : 0.42f) * sine(g[i]); break;
				case 1: y += 0.2f * tri(g[i]); break;
				case 2: y += (i ? 0.13f : 0.36f) * mix(sine(g[i]), 0.7f * square(g[i], a), p[6]); break;
				default: y += (i ? 0.17f : 0.26f) * saw(g[i], a);
			}
		}
		switch (v) {
			case 0: y = tanhF(s[2] * 1.05f * y) * (0.75f + 0.25f / s[2]); break;
			case 1: case 3: case 5: f[0].run(y); y = f[0].lp; break;
			case 4: f[0].run(y); y = f[0].lp; break;
			default: break;
		}
		if (v == 3 || v == 4) {
			// The fundamental, an octave under it, two at the end of the travel.
			ph[3] += w[0] * (p[7] > 0.66f ? 0.25f : 0.5f);
			ph[3] -= std::floor(ph[3]);
			y += (p[7] > 0.66f ? 2.f * (p[7] - 0.16f) : 1.2f * p[7]) * (v == 4 ? 0.8f : 0.5f) * sine(ph[3]);
			if (v == 4)
				y = tanhF(s[2] * y) * (0.7f + 0.3f / s[2]);
		}
		y *= hit * e[0];
		e[0] *= k[0];
		e[1] *= k[1];
		return y;
	}
#endif
