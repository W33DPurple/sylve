// FORÊT — WIRES: a guy wire, a coil, a rail, the ice of a lake (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// Sources [WIRES] (ref/moteurs/wires/SOURCES.md): a wave that bends a bar goes the faster the higher it is (its speed as the root
// of the frequency), so a blow far away is heard as a fall: f arrives at t = D / sqrt(f), and each echo makes the way
// twice more, 3 D, 5 D; the coil of a toy and the cable of a mast do it (Crawford, 1987; Parker, Penttinen, Bilbao and Abel, 2010);
// the blaster of the cinema is a hammer on such a cable (Burtt); on a lake the ice sings one note before the fall, where the
// wave of the ice goes as fast as sound does in air: frequency x thickness is a constant (48 Hz m on sea ice). A clamped
// ruler: f as 1 / length squared, partials 1, 6.27, 17.55. (est.): the lengths D, the losses, the tension that sets the last note.
//   LENGTH  D, how far the blow is;  ECHOES  what comes back;  HAMMER  the blow itself;  RUST  the top is lost, it rattles.
#define WIR_NOMS ("TUNE", "DECAY", "LENGTH", "ECHOES", "HAMMER", "RUST", "", "", "", "")
#define BOITE_WIRES(X) \
	X(WIR_KICK, "WR MAST", V_KICK, 51.9131f, 18.f, 1.f, WIR_NOMS, \
	  (0.5f, 0.5f, 0.35f, 0.15f, 0.4f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES MAST (the fall of a cable down to its note; press = LENGTH)") \
	X(WIR_BLST, "WR BLAST", V_FX, 138.591f, 24.f, 1.f, WIR_NOMS, \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES BLASTER (a hammer on a guy wire; press = LENGTH)") \
	X(WIR_SLNK, "WR COIL", V_TOM, 92.4986f, 24.f, 1.f, WIR_NOMS, \
	  (0.5f, 0.5f, 0.45f, 0.75f, 0.25f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES COIL (a long spring, its echoes; press = LENGTH)") \
	X(WIR_ICE, "WR ICE", V_TONAL, 466.1638f, 24.f, 1.f, ("TUNE", "DECAY", "LENGTH", "ECHOES", "SINGING", "CRACK", "", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.3f, 0.6f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES ICE (a stone on a frozen lake; press = LENGTH)") \
	X(WIR_RAIL, "WR RAIL", V_METAL, 311.127f, 24.f, 1.f, WIR_NOMS, \
	  (0.5f, 0.5f, 0.4f, 0.4f, 0.55f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES RAIL (it hums before the train; press = LENGTH)") \
	X(WIR_TANK, "WR TANK", V_SNARE, 0.f, 0.f, 1.f, WIR_NOMS, \
	  (0.5f, 0.45f, 0.35f, 0.6f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES SPRING TANK (kicked; press = LENGTH)") \
	X(WIR_FNCE, "WR FENCE", V_CH, 0.f, 0.f, 1.f, WIR_NOMS, \
	  (0.5f, 0.45f, 0.3f, 0.5f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES FENCE (a stick along the links; press = LENGTH)") \
	X(WIR_RULE, "WR RULER", V_BASS, 73.4162f, 30.f, 1.f, ("TUNE", "DECAY", "PULL", "BUZZ", "FLICK", "DESK", "", "", "", ""), \
	  (0.5f, 0.5f, 0.3f, 0.5f, 0.4f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "WIRES RULER (at the edge of a desk; press = PULL)")
#ifdef BOITES_CORPS
	void startWires() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		next = 1;
		for (int i = 0; i < 32; i++)  // line: 0.. the falls' steps, 8.. how these move, 16.. their levels, 24.. when they left
			line[i] = 0.f;
		for (int i = 0; i < 6; i++)
			g[i] = 0.f;
		s[0] = 0.f;
	}
	/// Fall `i`, whose blow was `t` ago at distance `D`: the step of its phase and its level.
	void fallOf(int i, float t, float D, float level, float last) {
		const float cap = 13000.f;
		const float f1 = t > 1e-4f ? (D / t) * (D / t) : 1e9f;
		const float hi = f1 > cap ? cap : f1, at = std::sqrt(hi * hi + last * last);  // a stiff wire that is also stretched
		// The top comes first, a little of it; most of the blow is in the middle.
		float a = f1 >= cap ? 0.f : level * std::sqrt(std::sqrt(f1 / cap)) * (1.f - (f1 / cap) * (f1 / cap)) * 1.5f;
		if (last > 0.f)
			a = a < level * 0.35f && f1 < 0.2f * cap ? level * 0.35f : a;  // the tension's note stays
		const float to = (at > 0.45f * sr ? 0.45f * sr : at) * dt;
		if (line[i] == 0.f)
			line[i] = to;
		line[8 + i] = (to - line[i]) / kTick;
		line[16 + i] = a;
	}
	float runFalls(int count) {
		float y = 0.f;
		for (int i = 0; i < count; i++) {
			line[i] += line[8 + i];
			ph[i] += line[i];
			ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
			g[i] += 900.f * dt * (line[16 + i] - g[i]);
			if (g[i] > 1e-5f)
				y += g[i] * sine(ph[i]);
		}
		return y;
	}
	void tickWires() {
		static const float len[8] = {0.42f, 0.5f, 0.55f, 0.9f, 1.1f, 0.3f, 0.13f, 0.42f};
		const float t = age * dt, tl = len[kind - WIR_KICK] * expo(0.25f, 4.f, p[1]);
		w[1] = tl;
		k[0] = fall(tl);
		k[1] = fall(kind == WIR_TANK ? 0.05f : kind == WIR_FNCE ? 0.012f : 0.045f);
		k[2] = fall(0.25f * tl);
		const bool own = kPitch[kind].semis > 0.f;
		const float shift = own ? 1.f : tuneBy(24.f);
		if (kind == WIR_FNCE || kind == WIR_TANK) {
			// Many short falls, each from its own link: line[24 + i] is when it was struck.
			for (int i = 0; i < 6; i++) {
				const float since = (static_cast<float>(age) - line[24 + i]) * dt;
				const float D = (kind == WIR_FNCE ? expo(0.12f, 1.1f, p[2]) : expo(0.35f, 3.6f, p[2]) * (1.f + 0.9f * i)) * std::sqrt(shift) * (1.f + 0.17f * (i & 3));
				fallOf(i, i < pos || kind == WIR_TANK ? since : 0.f, D, kind == WIR_FNCE ? 0.5f : 0.42f * std::pow(0.4f + 0.55f * p[3], static_cast<float>(i)), kind == WIR_TANK ? 85.f * shift : 700.f * shift);
			}
		}
		else if (kind != WIR_RULE) {
			const float D = kind == WIR_KICK ? expo(0.1f, 1.7f, p[2]) : kind == WIR_RAIL ? expo(0.5f, 5.f, p[2]) : expo(0.5f, 7.f, p[2]);
			for (int i = 0; i < 6; i++)
				fallOf(i, t, D * (1.f + 2.f * i) * (hz / kPitch[kind].hz > 4.f ? 2.f : std::sqrt(hz / kPitch[kind].hz)), (i ? 0.85f : 1.f) * std::pow(p[3] < 0.01f && i ? 0.f : 0.25f + 0.65f * p[3], static_cast<float>(i)), i || kind == WIR_ICE || kind == WIR_RAIL ? (i ? 0.6f * hz : 0.f) : hz);
		}
		if (kind == WIR_ICE)
			m[0].tune(hz, 0.55f * tl, sr), m[1].tune(hz * 1.0045f, 0.4f * tl, sr);
		else if (kind == WIR_RAIL) {
			static const float bar[5] = {1.f, 2.757f, 5.404f, 8.933f, 13.35f};
			for (int i = 0; i < 5; i++)
				m[i].tune(hz * bar[i], tl / (1.f + 0.5f * i) * (1.f - 0.6f * p[5]), sr);
		}
		else if (kind == WIR_RULE) {
			// PULL: the ruler is drawn in, shorter and shorter: f as 1 / length squared.
			const float x = t / tl, l = 1.f - 0.62f * p[2] * (x > 1.f ? 1.f : x);
			w[0] = hz / (l * l);
			m[0].tune(w[0], 1.3f * tl, sr);
			m[1].tune(w[0] * 6.267f, 0.18f * tl, sr);
			m[2].tune(w[0] * 17.55f, 0.07f * tl, sr);
			for (int i = 3; i < 6; i++)
				m[i].tune(i == 3 ? 205.f : i == 4 ? 390.f : 730.f, 0.05f, sr);
		}
		f[0].set(kind == WIR_KICK ? 1300.f : kind == WIR_FNCE ? 6000.f : 2800.f, 0.7f, sr);
		f[1].set(expo(17000.f, kind == WIR_FNCE ? 3500.f : 1500.f, p[5]), 0.7f, sr);
		f[2].set(kind == WIR_FNCE ? 1400.f : 25.f, 0.7f, sr);
	}
	float runWires() {
		const float n = white(), amp = 0.3f + 0.7f * vel;
		float y = 0.f;
		f[0].run(n);
		switch (kind) {
			case WIR_FNCE:
				if (due()) {  // the stick meets a link after the other
					const int i = pos % 6;
					line[24 + i] = static_cast<float>(age);
					line[i] = 0.f;
					e[1] = 1.f;
					pos++;
					next = pos < 1 + static_cast<int>(11.99f * p[3]) ? secs(0.011f * expo(0.6f, 2.f, p[1]) * (0.7f + 0.6f * u01())) : 0;
				}
				y = 1.2f * e[0] * runFalls(6) + (2.f + 4.f * p[4]) * p[4] * e[1] * f[0].bp;
				y += 1.8f * p[5] * std::fabs(y) * f[0].hp;
				break;
			case WIR_TANK:
				next = 0;
				y = runFalls(6);
				y = e[0] * (y + 1.3f * p[5] * std::fabs(y) * f[0].bp) + 1.7f * p[4] * e[1] * (0.7f * f[0].bp + 0.5f * f[0].lp);
				break;
			case WIR_RULE: {
				if (due()) {
					m[0].re += 0.9f;
					m[1].re += 0.55f * p[4];
					m[2].re += 0.35f * p[4] * p[4];
					e[1] = p[4];
				}
				const float r = m[0].run(0.f), above = m[1].run(0.f) + m[2].run(0.f);
				// The way down is stopped by the desk: the harder it swings the longer it knocks.
				const float edge = 0.55f - 0.5f * p[3], over = r < -edge ? -edge - r : 0.f;
				const float knock = over > 0.f && s[0] <= 0.f ? 1.f : 0.f;
				s[0] = over;
				for (int i = 3; i < 6; i++)
					m[i].re += knock * 0.5f * p[5] * (0.2f + e[0]);
				e[2] = knock > 0.f ? 0.25f + 0.75f * e[0] : e[2];
				y = r + 0.6f * p[3] * over + above + m[3].run(0.f) + m[4].run(0.f) + m[5].run(0.f) + 0.7f * p[3] * e[2] * f[0].bp + 0.5f * e[1] * f[0].hp;
				e[2] *= 1.f - 0.6f * dt * 900.f;
				e[2] = e[0] < 1e-3f ? 0.f : e[2];
				break;
			}
			default: {
				if (due()) {
					if (kind == WIR_ICE)
						m[0].re += 0.8f * p[4], m[1].re += 0.6f * p[4];
					else if (kind == WIR_RAIL)
						for (int i = 0; i < 5; i++)
							m[i].re += 0.55f * std::pow(0.3f + 0.75f * p[4], static_cast<float>(i));
				}
				const float falls = e[0] * runFalls(p[3] < 0.01f ? 1 : 6);
				if (kind == WIR_KICK)
					y = 0.95f * falls + (1.f + 6.f * p[4]) * p[4] * e[1] * e[1] * (f[0].lp + 1.2f * f[0].bp);
				else if (kind == WIR_ICE)
					y = 0.8f * falls + rings() + 1.4f * p[5] * e[1] * (0.6f * f[0].bp + 0.6f * f[0].hp);
				else if (kind == WIR_RAIL)
					y = 0.5f * falls + rings() + 1.1f * p[4] * e[1] * e[1] * f[0].bp;
				else
					y = drive(0.85f * falls + (kind == WIR_SLNK ? 3.f : 1.3f) * p[4] * e[1] * f[0].bp, kind == WIR_BLST ? 0.5f * p[4] : 0.f, 6.f);
				y += 0.9f * p[5] * std::fabs(y) * f[0].bp;  // the strands rattle against each other
			}
		}
		f[1].run(y);
		f[2].run(f[1].lp);
		if (kind != WIR_RULE)
			e[2] = 0.f;
		e[0] *= k[0];
		e[1] *= k[1];
		hits = next > 0 ? 1 : 0;
		return amp * f[2].hp;
	}
#endif
