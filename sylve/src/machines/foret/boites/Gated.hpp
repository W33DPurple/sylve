// FORÊT — GATED: the drums of 1980 to 1989, their room shut by a gate (lot 2612). Read INSIDE boites::Voice (Boites.hpp).
// Sources [GATED] (ref/moteurs/gated/SOURCES.md): a strong reverberation, heavily compressed, then a noise gate that cuts its tail;
// later the "non linear" programs of the digital units that draw the same shape, a level that holds and stops; the drum
// machines of the end of the decade recorded that room in their memories. So: a drum, a room it feeds (a diffuse noise
// and five modes of its own), a compressor that brings the room up as the drum falls, a gate, then the converter.
// (est.): the times, the modes, the colours; the reversed snare and the orchestra hit are built, nothing is sampled.
//   ROOM   how much of it;  HOLD  how long the gate stays open;  SIZE  small and bright .. large and dark;
//   GRAIN  the converter, 40 kHz and 12 bits .. 5 kHz and 6 bits.
#define BOITE_GATED(X) \
	X(GAT_KICK, "GT KICK", V_KICK, 51.9131f, 18.f, 1.f, ("TUNE", "DECAY", "ROOM", "HOLD", "SIZE", "CLICK", "GRAIN", "", "", ""), \
	  (0.5f, 0.4f, 0.4f, 0.4f, 0.5f, 0.45f, 0.2f, 0.5f, 0.5f, 0.5f), "GATED KICK (press = ROOM)") \
	X(GAT_SNAR, "GT SNARE", V_SNARE, 185.f, 24.f, 1.f, ("TUNE", "DECAY", "ROOM", "HOLD", "SIZE", "WIRES", "GRAIN", "", "", ""), \
	  (0.5f, 0.4f, 0.6f, 0.5f, 0.45f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f), "GATED SNARE (press = ROOM)") \
	X(GAT_TOM, "GT TOM", V_TOM, 98.f, 24.f, 1.f, ("TUNE", "DECAY", "ROOM", "HOLD", "SIZE", "BEND", "GRAIN", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.6f, 0.6f, 0.4f, 0.15f, 0.5f, 0.5f, 0.5f), "GATED TOM (press = ROOM)") \
	X(GAT_CLAP, "GT CLAP", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "ROOM", "HOLD", "SIZE", "HANDS", "GRAIN", "", "", ""), \
	  (0.5f, 0.4f, 0.6f, 0.45f, 0.35f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f), "GATED CLAP (press = ROOM)") \
	X(GAT_TAMB, "GT TAMB", V_TAMB, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "ROOM", "HOLD", "SHAKE", "GRAIN", "", "", "", ""), \
	  (0.5f, 0.4f, 0.4f, 0.3f, 0.4f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "GATED TAMBOURINE (press = ROOM)") \
	X(GAT_CRSH, "GT CRASH", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "HOLD", "SHUT", "GRAIN", "", "", "", ""), \
	  (0.5f, 0.6f, 0.45f, 0.6f, 0.3f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "GATED CRASH (it holds, then the gate falls; press = METAL)") \
	X(GAT_BACK, "GT BACK", V_FX, 220.f, 24.f, 1.f, ("TUNE", "DECAY", "BODY", "CURVE", "SWEEP", "TONE", "GRAIN", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.4f, 0.45f, 0.6f, 0.2f, 0.5f, 0.5f, 0.5f), "GATED BACK (a snare played backwards; press = BODY)") \
	X(GAT_HIT, "GT HIT", V_TONAL, 130.8128f, 24.f, 1.f, ("TUNE", "DECAY", "BRASS", "HOLD", "CHORD", "DRUM", "ROOM", "GRAIN", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.35f, 0.4f, 0.5f, 0.4f, 0.35f, 0.5f, 0.5f), "GATED HIT (the whole orchestra on one beat; press = BRASS)")
#ifdef BOITES_CORPS
	void startGated() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		next = kind == GAT_CLAP || kind == GAT_TAMB ? 1 : 0;
		s[0] = s[1] = s[4] = 0.f;
		if (!again_)
			s[3] = 0.f;
		s[2] = 1.f;  // the converter reads its first value now
	}
	/// Which control each voice gives to the room, its gate, its size and the converter (-1: none).
	float gate(int what) const {
		static const int8_t at[8][4] = {{2, 3, 4, 6}, {2, 3, 4, 6}, {2, 3, 4, 6}, {2, 3, 4, 6}, {2, 3, -1, 5}, {-1, 3, -1, 5}, {-1, -1, -1, 6}, {6, 3, -1, 7}};
		const int i = at[kind - GAT_KICK][what];
		return i < 0 ? 0.45f : p[i];
	}
	void tickGated() {
		static const float longest[8] = {1.4f, 1.2f, 2.2f, 0.7f, 0.9f, 5.f, 1.8f, 2.4f}, shortest[8] = {0.08f, 0.05f, 0.1f, 0.04f, 0.03f, 0.3f, 0.09f, 0.1f};
		const int v = kind - GAT_KICK;
		const float d = expo(shortest[v], longest[v], p[1]), size = gate(2);
		k[0] = fall(d);
		k[1] = fall(v == 2 ? 0.16f : 0.055f);
		// The gate: open for HOLD, then shut in 12 ms (the crash and its SHUT apart).
		const float hold = v == 5 ? expo(0.05f, 1.6f, p[3]) : expo(0.05f, 0.75f, gate(1));
		const float shut = v == 5 ? expo(0.015f, 1.2f, p[4]) : 0.02f;
		k[2] = age * dt < hold ? 1.f : fall(shut);
		if (v == 6) {  // backwards: from nothing to all in DECAY, then nothing
			w[0] = d;
			w[1] = expo(1.2f, 9.f, p[3]);
			k[0] = k[2] = age * dt < d ? 1.f : fall(0.008f);
			f[0].set(expo(1200.f, 13000.f, p[5]), 0.8f, sr);
			f[1].set(700.f, 0.7f, sr);
		}
		w[2] = gate(0) * gate(0) * 1.5f;
		w[3] = 1.f - std::exp(-dt / (v == 5 || v == 7 ? 0.0009f : expo(0.002f, 0.022f, size)));  // the room fills
		// The room: dark when it is large; its modes round the pitch of the drum.
		f[2].set(expo(9500.f, 1900.f, size) * (v == 4 ? 1.5f : 1.f), 0.75f, sr);
		f[3].set(v == 0 ? 70.f : v == 2 ? 95.f : v == 4 ? 2600.f : 220.f, 0.7f, sr);
		if (v <= 2 || v == 7) {
			static const float r[5] = {1.f, 1.47f, 2.13f, 2.89f, 3.61f};
			for (int i = 0; i < 5; i++)
				m[i].tune((v == 0 ? 1.9f : v == 1 ? 1.31f : v == 7 ? 0.5f : 1.08f) * hz * r[i], 0.35f + 0.9f * size, sr);
		}
		else if (v == 4) {
			static const float r[6] = {1.f, 1.21f, 1.43f, 1.69f, 1.97f, 2.31f};
			for (int i = 0; i < 6; i++)
				m[i].tune(5100.f * tuneBy(18.f) * r[i], 0.4f * d + 0.02f, sr);
			g[1] = fall(expo(0.012f, 0.16f, p[1]));  // DECAY: the hand on the skin
		}
		if (v == 3)
			f[0].set(1250.f * tuneBy(18.f), 1.8f, sr);
		else if (v == 1)
			f[0].set(expo(2600.f, 6200.f, p[5]), 0.7f, sr);
		else if (v == 5)
			f[0].set(expo(6500.f, 3200.f, p[2]) * tuneBy(18.f), 0.9f, sr);
		else if (v == 7) {
			f[0].set(expo(500.f, 9000.f, p[2]) * fexp2(1.8f * p[2] * e[1]), 0.9f, sr);
			// Strings on three octaves, the brass on the third and the fifth.
			static const float third[4] = {2.f, 2.f, 2.3784f, 2.5198f}, fifth[4] = {2.f, 2.9966f, 2.9966f, 2.9966f};
			const int chord = stepAt(4, p[4]);
			g[1] = 1.f, g[2] = 2.006f, g[3] = third[chord], g[4] = fifth[chord], g[5] = 4.013f;
		}
		// The converter: its clock and its steps.
		const float grain = gate(3);
		w[4] = expo(40000.f, 4800.f, grain) * dt;
		w[6] = std::exp2(11.f - 6.f * grain);
		g[0] = 1.f - std::exp(-kTau * 15000.f * dt);  // what smooths its stairs
	}
	float runGated() {
		const float hit = 0.35f + 0.65f * vel, n = white(), t = age * dt;
		const int v = kind - GAT_KICK;
		float dry = 0.f, feed = 0.f;  // what is heard near, what wakes the modes of the room
		switch (v) {
			case 0:
				turn(0, hz * fexp2(2.6f * e[1]));
				dry = 1.1f * tanhF(1.5f * sine(ph[0]) * e[0]) + p[5] * peak(0.0022f) + 0.4f * p[5] * n * e[1] * e[1] * e[1];
				feed = 26.f * dt * dry;
				break;
			case 1:
				turn(0, hz * fexp2(0.7f * e[1]));
				turn(1, 1.62f * hz);
				f[0].run(n);
				dry = e[0] * (0.7f * sine(ph[0]) + 0.35f * sine(ph[1]) * e[1]) + p[5] * 1.3f * e[0] * (0.5f * f[0].hp + 0.5f * f[0].bp) + 0.6f * peak(0.0016f);
				feed = 34.f * dt * dry;
				break;
			case 2:
				turn(0, hz * fexp2(1.3f * p[5] * e[1]));
				dry = e[0] * (sine(ph[0]) + 0.22f * sine(1.593f * ph[0])) + 0.5f * peak(0.0024f);
				feed = 26.f * dt * dry;
				break;
			case 3:
				if (due()) {
					const int hands = 1 + static_cast<int>(4.99f * p[5]);
					s[0] = hit * (0.75f + 0.25f * u01());
					next = ++pos < hands ? secs(0.007f + 0.009f * u01()) : 0;
				}
				s[0] *= pos > 0 && next == 0 ? k[0] : 1.f - 380.f * dt;
				f[0].run(n * s[0]);
				dry = 2.2f * f[0].bp + 0.4f * f[0].hp;
				break;
			case 4:
				if (due()) {
					const int times = 1 + static_cast<int>(4.99f * p[4]);
					s[0] = hit * (pos ? 0.45f + 0.35f * u01() : 1.f);
					next = ++pos < times ? secs(0.018f + 0.022f * u01()) : 0;
				}
				s[0] *= g[1];
				for (int i = 0; i < 6; i++)
					dry += m[i].run(2400.f * dt * n * s[0] * (i & 1 ? 1.f : -1.f));
				dry = 1.5f * dry + 0.25f * n * s[0];
				break;
			case 5: {
				static const float r[6] = {1.f, 1.342f, 1.623f, 2.137f, 2.571f, 3.193f};
				for (int i = 0; i < 6; i++) {
					turn(i, 397.f * r[i]);
					dry += ph[i] < 0.5f ? 0.3f : -0.3f;
				}
				f[0].run(mix(1.6f * n, 1.5f * dry, p[2]));
				dry = e[0] * (f[0].hp + 0.35f * f[0].bp) * (1.f - std::exp(-t / 0.0012f)) + 0.3f * n * peak(0.003f);
				break;
			}
			case 6: {
				const float left = t / w[0], up = left < 1.f ? std::exp(-w[1] * (1.f - left)) : 1.f;
				turn(0, hz * fexp2(1.6f * p[4] * (left < 1.f ? left * left : 1.f)));
				f[0].run(n);
				f[1].run(f[0].lp);
				dry = hit * up * e[0] * (0.9f * p[2] * sine(ph[0]) + 1.5f * f[1].hp);
				break;
			}
			default: {
				for (int i = 0; i < 5; i++) {
					const float at = hz * g[1 + i];
					turn(i, at);
					dry += 0.24f * saw(ph[i], at * dt < 0.45f ? at * dt : 0.45f);
				}
				f[0].run(dry + 0.5f * n * e[1] * e[1]);
				dry = e[0] * 1.3f * f[0].lp;
				feed = 90.f * dt * p[5] * peak(0.006f);
			}
		}
		// The compressor holds the room while the drum falls: it is the gate that ends it.
		s[1] += (e[2] - s[1]) * w[3];
		f[2].run(n);
		f[3].run(f[2].lp);
		float room = 0.f, dense = 1.f;
		if (v <= 2 || v == 7)
			for (int i = 0; i < 5; i++)
				room += m[i].run(feed * hit);
		if (v <= 2 || v == 7) {
			dense = std::fabs(room);
			dense = 0.55f + 0.45f * (dense > 1.f ? 1.f : dense);
		}
		room = v == 5 || v == 6 ? 0.f : 1.1f * room + (v == 0 ? 0.42f : v == 2 ? 0.5f : 0.8f) * dense * f[3].hp;
		float y = (v == 3 || v == 4 || v == 6 ? dry : hit * dry) + (v == 7 ? 1.4f * room * p[5] : 0.f) + w[2] * hit * s[1] * room;
		if (v == 5 || v == 7)
			y *= s[1];
		// The converter: a value held between two clocks, on its steps.
		s[2] += w[4];
		if (s[2] >= 1.f) {
			s[2] -= std::floor(s[2]);
			s[4] = std::floor(y * w[6] + 0.5f) / w[6];
		}
		s[3] += (s[4] - s[3]) * g[0];
		e[0] *= k[0];
		e[1] *= k[1];
		e[2] *= k[2];
		hits = next > 0 ? 1 : 0;
		return s[3];
	}
#endif
