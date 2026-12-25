// FORÊT — VACTROL: percussion through a lamp and a resistor that sees it (lot 2512c). Read INSIDE boites::Voice.
// After the plucked low-pass gate of the West Coast. Sources [LPG] (ref/moteurs/vactrol/SOURCES.md): J. Parker and S.
// D'Angelo's model of the Buchla gate: a two-pole low-pass whose cutoff is the vactrol's resistance, the level going
// with it; a vactrol opens fast and shuts slowly, and slower as it darkens; the bongo of the 1960s is an oscillator
// bent by another behind such a gate. (est.): the times, how far the cutoff goes, FOLD, the drops.
//   What no other box has here: the brightness and the level are ONE thing that falls, and the lamp REMEMBERS: struck
//   again before it is dark, the next stroke is longer and brighter (AFTERGLO).
#define LG_NOMS(dernier) ("TUNE", "DECAY", "FM", "RATIO", "FOLD", "AFTERGLO", "RESO", dernier, "", "")
#define BOITE_VACTROL(X) \
	X(LG_THUD, "LG THUD", V_KICK, 49.f, 18.f, 1.f, LG_NOMS("BEND"), \
	  (0.5f, 0.5f, 0.3f, 0.3f, 0.2f, 0.45f, 0.35f, 0.45f, 0.5f, 0.5f), "VACTROL KICK (a gate of light; press = FM)") \
	X(LG_BNGO, "LG BONGO", V_CONGA, 174.6141f, 24.f, 1.f, LG_NOMS("BEND"), \
	  (0.5f, 0.5f, 0.35f, 0.42f, 0.15f, 0.4f, 0.25f, 0.12f, 0.5f, 0.5f), "VACTROL BONGO (the West Coast's; press = FM)") \
	X(LG_PING, "LG PING", V_TONAL, 392.f, 24.f, 1.f, LG_NOMS("BEND"), \
	  (0.5f, 0.55f, 0.15f, 0.7f, 0.3f, 0.6f, 0.3f, 0.f, 0.5f, 0.5f), "VACTROL PING (press = FM)") \
	X(LG_CLNG, "LG CLANG", V_METAL, 233.0819f, 24.f, 1.f, LG_NOMS("BEND"), \
	  (0.5f, 0.55f, 0.7f, 0.86f, 0.25f, 0.5f, 0.2f, 0.f, 0.5f, 0.5f), "VACTROL CLANG (two oscillators that disagree; press = FM)") \
	X(LG_DRIP, "LG DRIP", V_FX, 523.2511f, 24.f, 1.f, LG_NOMS("SCATTER"), \
	  (0.5f, 0.35f, 0.2f, 0.25f, 0.f, 0.3f, 0.55f, 0.5f, 0.5f, 0.5f), "VACTROL DRIP (drops, each at its own height; press = FM)") \
	X(LG_RAIN, "LG NOISE", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "GRAIN", "BODY", "FOLD", "AFTERGLO", "RESO", "SNAP", "", ""), \
	  (0.5f, 0.5f, 0.25f, 0.4f, 0.1f, 0.4f, 0.3f, 0.5f, 0.5f, 0.5f), "VACTROL NOISE (it darkens as it dies; press = GRAIN)") \
	X(LG_TICK, "LG TICK", V_CH, 0.f, 0.f, 1.f, LG_NOMS("AIR"), \
	  (0.5f, 0.35f, 0.65f, 0.8f, 0.2f, 0.3f, 0.2f, 0.45f, 0.5f, 0.5f), "VACTROL TICK (press = FM)")
#ifdef BOITES_CORPS
	void startVactrol() {
		// The lamp: what it still gives, and the new pulse.
		lit = again_ ? lit : 0.f;
		w[6] = (0.35f + 0.65f * vel) * 0.8f + 0.55f * p[5] * lit;
		w[6] = w[6] > 1.25f ? 1.25f : w[6];
		s[2] = 1.f;                    // the pulse is on
		e[0] = 1.f;
		e[1] = 1.f;
		if (!again_)
			s[0] = 0.f;
		w[5] = kind == LG_DRIP ? 1.6f * p[7] * rnd.next() : 0.f;  // octaves: this drop's
	}
	void tickVactrol() {
		static const float tau[7] = {0.075f, 0.055f, 0.11f, 0.13f, 0.03f, 0.05f, 0.022f};
		const float tc = tau[kind - LG_THUD] * expo(0.2f, 6.f, p[1]);
		const bool noise = kind == LG_RAIN;
		// Dark, the resistor is slower: that is the tail of these sounds.
		k[0] = std::exp(-kTick * dt / (tc * (0.55f + (0.4f + 3.2f * p[5]) * (1.f - (lit > 1.f ? 1.f : lit)))));
		k[1] = fall(0.04f);
		if (s[2] > 0.f) {
			lit += (w[6] - lit) * (1.f - std::exp(-kTick * dt / 0.0011f));
			if (age * dt > 0.0035f)
				s[2] = 0.f;
		}
		else
			lit *= k[0];
		if (lit < 2e-3f && s[2] <= 0.f) {
			lit = lit < 1e-4f ? 0.f : 0.9f * lit;
			e[0] = lit > 0.f ? 1.f : 0.f;
		}
		const float open = lit * lit;
		const float low = noise ? 90.f : 1.5f * (kind == LG_TICK ? 2000.f : hz), top = noise || kind == LG_TICK ? 15000.f : 11000.f;
		f[0].set(low + (top - low) * open * lit, 0.62f + 6.f * p[6] * p[6], sr);
		w[4] = std::pow(lit, 0.8f);
		w[3] = (w[4] - s[3]) / kTick;  // the level goes in a straight line between two ticks
		// The two oscillators.
		const float bend = kind == LG_DRIP ? -1.1f * e[1] + w[5] : kind == LG_TICK ? 0.f : kind == LG_RAIN ? 2.f * past(7, 0.5f, 3.f) * e[1] : (kind == LG_BNGO || kind == LG_PING ? 1.6f : 3.2f) * p[7] * e[1];
		const float at = (kind == LG_TICK ? 2637.f * tuneBy(24.f) : kind == LG_RAIN ? 196.f * tuneBy(24.f) : hz) * std::exp2(bend);
		w[0] = at * dt;
		w[1] = at * expo(0.35f, 7.3f, p[3]) * dt;
		w[2] = 1.3f * p[2] * p[2];
		w[1] = w[1] > 0.4f ? 0.4f : w[1];
	}
	float runVactrol() {
		s[3] += w[3];
		float x;
		if (kind == LG_RAIN) {
			// GRAIN: from a white noise to a noise held longer and longer.
			s[1] += 1.f - 0.97f * std::sqrt(p[2]);
			if (s[1] >= 1.f) {
				s[1] -= 1.f;
				s[0] = rnd.next();
			}
			ph[0] += w[0];
			ph[0] -= std::floor(ph[0]);
			x = 0.9f * s[0] + 0.9f * p[3] * sine(ph[0] + 0.2f * p[7] * e[1] * s[0]);
			x += 1.2f * past(7, 0.5f, 3.f) * e[1] * s[0];
		}
		else {
			ph[1] += w[1];
			ph[1] -= std::floor(ph[1]);
			ph[0] += w[0];
			ph[0] -= std::floor(ph[0]);
			x = sine(ph[0] + w[2] * (0.35f + 0.65f * s[3]) * sine(ph[1]));
			if (kind == LG_TICK)
				x += 1.3f * p[7] * white();
		}
		if (p[4] > 0.01f)
			x = mix(x, sine(x * (0.25f + 0.85f * p[4])) * 1.05f, p[4] < 0.2f ? 5.f * p[4] : 1.f);
		f[0].run(x);
		e[1] *= k[1];
		const float y = s[3] * f[0].lp * (1.f - 0.3f * p[6]);
		return kind == LG_RAIN ? y + 0.9f * past(7, 0.5f, 3.f) * e[1] * e[1] * s[3] * s[0] : y;  // SNAP: what leaks round the gate
	}
#endif
