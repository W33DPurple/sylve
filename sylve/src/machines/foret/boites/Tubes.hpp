// FORÊT — TUBES: the drums of a box of valves (lot 2512c). Read INSIDE boites::Voice (Boites.hpp).
// After the Wurlitzer Side Man (1959). Sources [SM] (ref/moteurs/sideman/SOURCES.md): vacuum tubes make ten
// percussion sounds, each on a button; a disc turns and its metal contacts, laid out in circles, strike them
// (34 to 150 beats a minute); a 12 inch loudspeaker and a tweeter in the cabinet; twelve dances. Its service
// diagram was not read: which ten sounds, the pitches, the times are (est.), so is every law below.
//   VALVE    a triode driven: its grid takes current on one side, it cuts off on the other;
//   CHOKE    that current charges the capacitor before the grid: a loud stroke shuts the valve, the end of the
//            sound comes back as it opens again;
//   CONTACT  the wiper leaves its stud and touches it again: one stroke is two or three;
//   CABINET  the big loudspeaker, its bump at 95 Hz, its top.
#define TB_NOMS ("TUNE", "DECAY", "VALVE", "CONTACT", "CHOKE", "CABINET", "", "", "", "")
#define TB_BRUIT ("TUNE", "DECAY", "VALVE", "CONTACT", "SWEEP", "CABINET", "", "", "", "")
#define BOITE_TUBES(X) \
	X(TB_KICK, "TB KICK", V_KICK, 62.f, 18.f, 1.f, TB_NOMS, \
	  (0.5f, 0.5f, 0.45f, 0.2f, 0.45f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES KICK (a valve that chokes and comes back; press = VALVE)") \
	X(TB_TOM, "TB TOM", V_TOM, 128.f, 18.f, 1.f, TB_NOMS, \
	  (0.5f, 0.5f, 0.4f, 0.25f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES TOM (press = VALVE)") \
	X(TB_LBLK, "TB BLK L", V_WOOD, 540.f, 18.f, 1.f, TB_NOMS, \
	  (0.5f, 0.5f, 0.35f, 0.3f, 0.2f, 0.65f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES LOW TEMPLE BLOCK (press = VALVE)") \
	X(TB_HBLK, "TB BLK H", V_WOOD, 800.f, 18.f, 1.f, TB_NOMS, \
	  (0.5f, 0.5f, 0.35f, 0.3f, 0.2f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES HIGH TEMPLE BLOCK (press = VALVE)") \
	X(TB_STIK, "TB STICK", V_CLAVE, 1750.f, 18.f, 1.f, TB_NOMS, \
	  (0.5f, 0.5f, 0.3f, 0.35f, 0.15f, 0.85f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES STICKS (press = VALVE)") \
	X(TB_BRSH, "TB BRUSH", V_SNARE, 0.f, 0.f, 1.f, TB_BRUIT, \
	  (0.5f, 0.5f, 0.35f, 0.3f, 0.55f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES BRUSH (a noise that swells and slides; press = VALVE)") \
	X(TB_CYM, "TB CYM", V_CYMBAL, 0.f, 0.f, 1.f, TB_BRUIT, \
	  (0.5f, 0.5f, 0.4f, 0.2f, 0.4f, 0.9f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES CYMBAL (press = VALVE)") \
	X(TB_MARC, "TB MARAC", V_SHAKER, 0.f, 0.f, 1.f, TB_BRUIT, \
	  (0.5f, 0.5f, 0.3f, 0.5f, 0.3f, 0.95f, 0.5f, 0.5f, 0.5f, 0.5f), "TUBES MARACAS (press = VALVE)")
#ifdef BOITES_CORPS
	bool tbTuned() const { return kind <= TB_STIK; }
	void startTubes() {
		e[0] = e[1] = 1.f;
		s[0] = 0.f;  // the grid's capacitor is empty
		if (tbTuned()) {
			tank[0].clear();
			tank[0].re = 1.f;
		}
		hits = p[3] > 0.02f ? (tbTuned() ? 2 : 4) : 0;  // (a brush of wire scrapes on, a stud is struck)
		s[2] = 1.f;
		next = static_cast<int>((0.0015f + 0.013f * p[3]) * sr);
	}
	void tickTubes() {
		static const float t60[8] = {0.42f, 0.34f, 0.1f, 0.08f, 0.035f, 0.26f, 0.95f, 0.07f};
		const float t = t60[kind - TB_KICK] * expo(0.25f, 4.f, p[1]);
		k[0] = fall(t);
		k[1] = fall(0.004f);
		w[0] = 1.f + 14.f * p[2] * p[2];
		// What a stroke at full comes out at, the two sides taken together.
		w[6] = 0.5f + (kind == TB_STIK && p[2] > 0.3f ? 5.f * (p[2] - 0.3f) : 0.f);  // the side that cuts off, sooner in the sticks
		w[1] = 2.f / (w[0] / (1.f + 0.9f * w[0]) + w[0] / (1.f + w[6] * w[0]));
		w[2] = 1.f - std::exp(-dt / 0.004f);
		w[5] = 1.f - std::exp(-dt / 0.0003f);
		w[3] = 1.f - std::exp(-dt / (0.07f + 0.08f * p[4]));
		f[1].set(expo(700.f, 12000.f, p[5]), 0.75f, sr);
		f[2].set(95.f, 1.6f, sr);
		if (tbTuned()) {
			// The oscillator starts loud and a little high: its valve draws the pitch down.
			tank[0].set(hz * (1.f + 0.1f * p[2] * tank[0].power()), kind == TB_STIK && p[3] < 0.35f ? t * (0.35f + 0.65f * p[3] / 0.35f) : t, sr);  // CONTACT low: dry sticks
			return;
		}
		// The noises: SWEEP moves the coil's pitch over the stroke, up for the brush, down for the others.
		const float at = kind == TB_BRSH ? 2100.f : kind == TB_CYM ? 6200.f : 5400.f, way = kind == TB_BRSH ? 1.f : -1.f;
		f[0].set(at * tuneBy(18.f) * std::exp2(way * (kind == TB_BRSH ? 1.8f : 2.6f) * p[4] * (0.5f - e[0])), kind == TB_BRSH ? 0.8f : kind == TB_CYM ? 1.2f : 2.6f, sr);
		w[4] = kind == TB_BRSH ? 0.016f : kind == TB_CYM ? 0.002f : 0.006f;
	}
	float runTubes() {
		if (hits > 0 && --next <= 0) {  // the wiper touches again
			hits--;
			const float again = p[3] * (hits ? 0.9f : 0.65f);
			next = static_cast<int>((0.0012f + (tbTuned() ? 0.01f : 0.022f) * (kind == TB_STIK ? past(3, 0.35f, 2.5f) : p[3])) * sr);
			e[1] = e[1] > again ? e[1] : again;
			if (tbTuned())
				tank[0].re += kind == TB_STIK && p[3] < 0.35f ? again * p[3] / 0.35f : again;
			else
				e[0] = e[0] > again ? e[0] : again;
		}
		const float n = white(), loud = 0.35f + 0.65f * vel;
		float x;
		if (tbTuned()) {
			const float scrape = kind != TB_STIK ? 0.05f + 0.35f * p[3] : p[3] < 0.35f ? 0.4928571f * p[3] * (p[3] / 0.35f) : 0.05f + 0.35f * past(3, 0.35f, 7.f);
			x = tank[0].run(0.f) + scrape * e[1] * n;
			e[0] = tank[0].power() > 1e-8f ? 1.f : 0.f;
		}
		else {
			const float rise = age * dt / w[4];
			f[0].run(n);
			x = (kind == TB_CYM ? 0.8f * f[0].hp + 0.5f * f[0].bp : 1.6f * f[0].k * f[0].bp) * e[0] * (0.35f + 0.65f * e[0]) * (rise < 1.f ? rise : 1.f);
			// Off its stud the wiper gives nothing: the noise is cut in pieces.
			s[2] += w[5] * ((hits > 0 && static_cast<float>(next) * dt < 0.013f * p[3] ? 1.f - 0.97f * std::sqrt(p[3]) : 1.f) - s[2]);
			x *= s[2] * (kind == TB_BRSH ? 1.6f : 1.2f);
			e[0] *= k[0];
		}
		e[1] *= k[1];
		float v = w[0] * loud * x;
		if (tbTuned()) {
			const float over = v > 0.5f ? v - 0.5f : 0.f;
			s[0] += (over - s[0]) * (over > s[0] ? w[2] : w[3]);
			v /= 1.f + (9.f * p[4] * p[4] + (kind == TB_STIK && p[4] > 0.15f ? 40.f * (p[4] - 0.15f) + 160.f * (p[4] - 0.15f) * (p[4] - 0.15f) : 0.f)) * s[0];
		}
		float y = w[1] * (v > 0.f ? v / (1.f + 0.9f * v) : v / (1.f - w[6] * v));
		s[1] += 170.f * dt * (y - s[1]);  // the output transformer passes no constant
		y -= s[1];
		f[1].run(y);
		f[2].run(y);
		return f[1].lp + 0.45f * (1.f - 0.6f * p[5]) * f[2].bp;
	}
#endif
