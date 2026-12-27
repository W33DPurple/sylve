// FORÊT — SCRAP: what is struck in a breaker's yard (lot 2612). Read INSIDE boites::Voice (Boites.hpp).
// Sources [SCRAP] (ref/moteurs/scrap/SOURCES.md): a free tube rings on 1 : 2.756 : 5.404 : 8.933; a disc held by its middle on
// the modes with 2, 3, 4, 5 nodal diameters, 1 : 2.33 : 4.11 : 6.30, each split in two when it is not perfectly round, the two
// beat; a plate that spins down on its rim turns faster and faster and stops at a finite time, the rate going as the time
// left to the power -1/3 (Euler's disk). (est.): the barrel and its water, the chain, the grinder, the door:
// their sizes and their timings.
//   LIQUID  the water left in the barrel bends its walls;   BOUNCE  the tube falls again, sooner each time;
//   SPLIT   how far a mode is from its twin;                FLEX    the blade bent by the hand, it wails;
//   LOAD    the grinder pressed on the steel, it slows.
#define BOITE_SCRAP(X) \
	X(SCR_DRUM, "SC DRUM", V_KICK, 61.7354f, 18.f, 1.f, ("TUNE", "DECAY", "SHELL", "LIQUID", "HARD", "LID", "", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.3f, 0.4f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "SCRAP DRUM (an oil barrel; press = SHELL)") \
	X(SCR_DOOR, "SC DOOR", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SLAM", "LATCH", "SHEET", "HALL", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.45f, 0.45f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "SCRAP DOOR (a container shut hard; press = SLAM)") \
	X(SCR_PIPE, "SC PIPE", V_METAL, 554.3653f, 24.f, 1.f, ("TUNE", "DECAY", "BOUNCE", "SPLIT", "HARD", "HOLLOW", "", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.35f, 0.5f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "SCRAP PIPE (a scaffold tube dropped; press = BOUNCE)") \
	X(SCR_CHAN, "SC CHAIN", V_SHAKER, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "LINKS", "SIZE", "PILE", "RUSH", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.4f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "SCRAP CHAIN (a chain let go in a heap; press = LINKS)") \
	X(SCR_BLAD, "SC BLADE", V_COWBELL, 369.9944f, 24.f, 1.f, ("TUNE", "DECAY", "FLEX", "RATE", "SPLIT", "HARD", "TEETH", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.45f, 0.4f, 0.5f, 0.25f, 0.5f, 0.5f, 0.5f), "SCRAP BLADE (a circular saw that is bent as it rings; press = FLEX)") \
	X(SCR_SPIN, "SC SPIN", V_FX, 415.3047f, 24.f, 1.f, ("TUNE", "DECAY", "SPEED", "RING", "SPLIT", "RUMBLE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.5f, 0.4f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "SCRAP SPIN (a hub cap that spins down, faster until it stops; press = SPEED)") \
	X(SCR_GRND, "SC GRIND", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "LOAD", "SPARKS", "DISC", "TONE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "SCRAP GRINDER (press = LOAD)")
#ifdef BOITES_CORPS
	void startScrap() {
		e[0] = e[1] = 1.f;
		e[2] = 0.f;
		if (kind == SCR_DRUM)
			e[2] = 1.f;
		pos = 0;
		next = kind == SCR_GRND ? 0 : 1;
		s[1] = s[2] = s[3] = s[4] = 0.f;
		if (kind == SCR_DOOR)
			hush();
	}
	void tickScrap() {
		static const float barrel[6] = {1.f, 2.31f, 3.56f, 4.93f, 6.71f, 9.14f};
		static const float tube[4] = {1.f, 2.756f, 5.404f, 8.933f};
		static const float disc[4] = {1.f, 2.33f, 4.11f, 6.30f};
		static const float sheet[8] = {1.f, 1.37f, 1.83f, 2.61f, 3.27f, 4.42f, 5.9f, 7.7f};
		const float d = p[1], hall = age * dt;
		switch (kind) {
			case SCR_DRUM: {
				// The water sways after the blow and takes the pitch of the walls with it.
				turn(0, 3.4f);
				const float sway = p[3] * p[3] * e[1];
				k[0] = fall(expo(0.12f, 2.f, d));
				k[1] = fall(expo(0.4f, 2.5f, d));
				k[2] = fall(0.03f);
				for (int i = 0; i < 6; i++) {
					const float t = i ? expo(0.1f, 2.6f, d) / (1.f + 0.25f * i) : expo(0.14f, 1.4f, d);
					const float bend = i ? sway * (0.22f * i * sine(static_cast<float>(age) * dt * 3.4f) - 0.12f * i) : 0.f;
					m[i].tune(hz * barrel[i] * fexp2(0.5f * bend), t, sr);
				}
				for (int i = 6; i < 8; i++)
					m[i].tune(hz * (i == 6 ? 23.7f : 31.4f), 0.06f + 0.1f * d, sr);
				f[0].set(expo(300.f, 3800.f, p[4]), 0.8f, sr);
				break;
			}
			case SCR_DOOR: {
				const float by = 88.f * tuneBy(24.f);
				k[0] = fall(expo(0.1f, 1.8f, d));
				k[1] = fall(expo(0.03f, 0.35f, d));
				k[2] = fall(0.03f);
				for (int i = 0; i < 8; i++)
					m[i].tune(by * sheet[i] * (1.f + 0.9f * p[4]), expo(0.08f, 1.3f, d) / (1.f + 0.13f * i), sr);
				f[0].set(expo(700.f, 4200.f, p[2]), 0.7f, sr);
				f[1].set(2900.f * tuneBy(12.f), 4.f, sr);
				break;
			}
			case SCR_PIPE: case SCR_BLAD: case SCR_SPIN: {
				const bool pipe = kind == SCR_PIPE, spin = kind == SCR_SPIN;
				const float split = (spin ? 0.06f : 0.02f) * p[pipe ? 3 : 4] * p[pipe ? 3 : 4];
				const float t = pipe ? expo(0.12f, 4.5f, d) : spin ? expo(0.03f, 0.8f, p[3]) : expo(0.15f, 5.f, d);
				float bend = 0.f;
				if (kind == SCR_BLAD) {
					turn(0, expo(1.2f, 14.f, p[3]) * kTick);
					bend = 0.55f * p[2] * p[2] * sine(ph[0]) * (1.f - std::exp(-hall / 0.05f));
				}
				for (int i = 0; i < 4; i++) {
					const float r = (pipe ? tube : disc)[i], f1 = hz * r * fexp2(bend / (1.f + 0.4f * i)), t60 = t / (1.f + 0.5f * i);
					m[2 * i].tune(f1, t60, sr);
					m[2 * i + 1].tune(f1 * (1.f + split), 0.92f * t60, sr);
				}
				k[0] = spin ? 1.f : fall(t);
				k[1] = fall(0.01f);
				k[2] = fall(0.03f);
				f[0].set(pipe ? hz * 0.93f : 5200.f, pipe ? 6.f : 0.8f, sr);
				if (spin) {
					f[1].set(150.f, 1.2f, sr);
					// The time left, and the turns of the rim it still has: (1 - t / T)^(-1/3).
					const float whole = expo(0.25f, 4.f, d), left = 1.f - hall / whole;
					if (left <= 0.f) {
						k[0] = fall(0.02f);
						next = 0;
						w[0] = 0.f;
					}
					else
						w[0] = expo(3.5f, 26.f, p[2]) / std::cbrt(left < 0.0008f ? 0.0008f : left);
					w[1] = left > 0.f ? 0.45f + 0.55f * left : 0.f;
				}
				break;
			}
			case SCR_CHAN:
				k[0] = fall(expo(0.08f, 2.4f, d));
				k[1] = fall(expo(0.1f, 2.4f, d));
				w[0] = expo(1700.f, 5200.f, 1.f - p[3]) * tuneBy(24.f);
				w[1] = 0.012f + 0.09f * p[3];
				f[0].set(expo(90.f, 260.f, 1.f - p[3]) * tuneBy(12.f), 2.f, sr);
				break;
			default: {  // the grinder
				k[0] = age * dt < expo(0.02f, 0.9f, d) ? 1.f : fall(0.09f);
				k[1] = fall(0.25f);
				// The motor slows under the hand, then finds its speed again.
				w[0] = expo(70.f, 210.f, p[4]) * tuneBy(18.f) * (1.f - 0.5f * p[2] * (1.f - e[1]));
				w[1] = 0.25f + 0.75f * p[2];
				f[0].set(expo(1400.f, 6800.f, p[5]) * (1.f - 0.25f * p[2] * (1.f - e[1])), expo(1.f, 5.f, p[2]), sr);
				f[1].set(6900.f, 9.f, sr);
				break;
			}
		}
	}
	float runScrap() {
		const float hit = 0.35f + 0.65f * vel, n = white();
		float y = 0.f;
		switch (kind) {
			case SCR_DRUM: {
				if (due()) {
					m[0].re += 1.2f * hit;
					for (int i = 1; i < 6; i++)
						m[i].re += hit * p[2] * (0.75f - 0.09f * i) * (0.4f + 0.6f * p[4]);
				}
				const float body = rings();
				// The lid hits its hoop each time the head comes up, for as long as it moves enough.
				if (s[1] <= 0.f && body > 0.f && p[5] > 0.f) {
					const float shock = std::sqrt(m[0].power()) - 0.12f;
					if (shock > 0.f) {
						m[6].re += 0.4f * p[5] * shock;
						m[7].re += 0.3f * p[5] * shock;
					}
				}
				s[1] = body;
				f[0].run(n * e[2]);
				y = body + hit * (0.5f + 0.9f * p[4]) * f[0].lp;
				break;
			}
			case SCR_DOOR: {
				if (due()) {
					// The leaf, then its latch, then what the latch still shakes.
					if (pos == 0) {
						for (int i = 0; i < 8; i++)
							m[i].re += hit * (i & 1 ? -0.42f : 0.42f) / (1.f + 0.12f * i);
						e[2] = 1.f;
						next = secs(0.028f + 0.03f * p[3]);
					}
					else {
						s[4] = hit * p[3] * (pos == 1 ? 1.f : 0.5f * u01());
						m[pos & 7].re += 0.12f * s[4];
						next = pos < 2 + static_cast<int>(7.f * p[3]) ? secs(0.008f + 0.022f * u01()) : 0;
					}
					pos++;
				}
				f[0].run(n * (e[2] + 0.55f * p[2] * e[1]));
				f[1].run(n * s[4]);
				s[4] *= 1.f - 700.f * dt;
				y = rings() + hit * (0.5f + p[2]) * (f[0].lp + 0.5f * f[0].bp) + 1.6f * f[1].bp;
				y = halo(y, 0.75f * p[5]);
				break;
			}
			case SCR_PIPE: case SCR_BLAD: {
				if (due()) {
					const float x = hit * std::pow(0.62f, static_cast<float>(pos));
					const float hard = p[kind == SCR_PIPE ? 4 : 5];
					for (int i = 0; i < 8; i++) {
						const float a = x * 0.42f / (1.f + (2.6f - 2.3f * hard) * static_cast<float>(i / 2));
						m[i].re += pos ? a * (0.6f + 0.4f * u01()) : a;
					}
					e[2] = x;
					if (kind == SCR_PIPE) {
						const int again = static_cast<int>(6.99f * p[2]);
						next = pos < again ? secs(0.16f * std::pow(0.68f, static_cast<float>(pos))) : 0;
					}
					pos++;
				}
				y = rings();
				if (kind == SCR_PIPE) {
					f[0].run(n * e[2]);
					y += 3.f * p[5] * f[0].bp;
				}
				else {
					// The teeth pass under the stick.
					f[0].run(n * e[2]);
					turn(1, 0.24f * hz);
					y += 2.2f * p[6] * p[6] * (0.5f * f[0].hp + 1.1f * tri(ph[1]) * f[0].bp);
				}
				break;
			}
			case SCR_SPIN: {
				turn(0, w[0]);
				if (next > 0 && (ph[0] < w[0] * dt || age == 0)) {
					const float x = hit * w[1] * (0.75f + 0.25f * rnd.next()) * (0.35f + 0.65f / (1.f + 0.03f * w[0]));
					for (int i = 0; i < 8; i++)
						m[i].re += 0.3f * x * (i & 1 ? 1.f : 0.8f) / (1.f + 0.35f * static_cast<float>(i / 2));
					e[2] = x;
				}
				f[0].run(n * (e[2] + 0.12f * p[5] * w[1]));
				f[1].run(n);
				y = rings() + hit * (0.35f * f[0].bp + 0.9f * p[5] * w[1] * f[1].bp * (0.6f + 0.4f * sine(ph[0])));
				y *= e[0];
				break;
			}
			case SCR_CHAN: {
				if (due()) {
					const float fast = p[5] > 0.5f ? 1.f + 6.f * (p[5] - 0.5f) * e[1] : 1.f + 6.f * (0.5f - p[5]) * (1.f - e[1]);
					ring(pos & 7, w[0] * std::exp2(1.1f * rnd.next()), w[1] * (0.5f + u01()), 0.55f * hit * std::sqrt(e[0]) * (0.25f + 0.75f * u01() * u01()));
					s[4] = hit * e[0] * u01();
					next = e[0] > 0.004f ? secs(2.f * u01() * expo(0.03f, 0.0028f, p[2]) / fast) : 0;
					pos++;
				}
				s[4] *= 1.f - 160.f * dt;
				f[0].run(n * s[4]);
				y = rings() + 3.f * p[4] * f[0].bp;
				break;
			}
			default: {  // the grinder
				turn(0, w[0]);
				const float teeth = saw(ph[0], w[0] * dt);
				// The steel is cut in bursts, one a turn of the disc; a spark is a grain that cracks.
				f[0].run(n * (0.45f + 0.55f * w[1] * (ph[0] < 0.5f ? 1.f : 0.25f)) + 0.35f * teeth * p[4]);
				const float spark = u01() < p[3] * p[3] * 900.f * dt ? hit * (0.4f + 0.6f * u01()) * whiteK * whiteK : 0.f;  // the same blow at any rate
				f[1].run(4.f * spark);
				y = e[0] * (0.45f * hit * (f[0].bp + 0.4f * f[0].hp + 0.28f * p[4] * teeth) + 1.4f * f[1].bp);
				break;
			}
		}
		hits = next > 0 ? 1 : 0;
		e[0] *= k[0];
		e[1] *= k[1];
		e[2] *= k[2];
		return y;
	}
#endif
