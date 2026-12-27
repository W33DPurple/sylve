// FORÊT — MOTORS: relays, magnets, stepping motors (lot 2512c). Read INSIDE boites::Voice (Boites.hpp).
// No drum machine: what plays when a printer, a floppy drive or a pinball plays. Sources [MOTORS]
// (ref/moteurs/motors/SOURCES.md): a stepping motor sounds at its step rate (440 steps a second, an A440), its box answers at
// some pitches; one note at a time; near its resonance it rattles. (est.): the box (eight modes of a sheet
// steel case), the bounces of a contact (a few in some milliseconds) and of a plunger, the printer's needles, the air.
//   CASE    the box around: from a tin to a cabinet;  RUB  the bearings, the grease gone.
#define BOITE_MOTORS(X) \
	X(MO_STEP, "MO STEP", V_BASS, 110.f, 30.f, 1.f, ("TUNE", "LENGTH", "ROUGH", "SLEW", "CASE", "RUB", "", "", "", ""), \
	  (0.5f, 0.45f, 0.55f, 0.35f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "MOTORS STEPPER (the floppy drive's note; press = ROUGH)") \
	X(MO_THNK, "MO THUNK", V_TOM, 87.3071f, 18.f, 1.f, ("TUNE", "DECAY", "HARD", "BOUNCE", "CASE", "RUB", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.45f, 0.4f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "MOTORS SOLENOID (a plunger that bounces; press = HARD)") \
	X(MO_RELY, "MO RELAY", V_RIM, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "BOUNCE", "GAP", "CASE", "SPARK", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.45f, 0.35f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "MOTORS RELAY (it closes, it opens; press = BOUNCE)") \
	X(MO_PRNT, "MO PRINT", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "SPEED", "INK", "CASE", "PAPER", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.6f, 0.45f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f), "MOTORS PRINTER (needles on paper; press = SPEED)") \
	X(MO_SRVO, "MO SERVO", V_FX, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "LOAD", "GEARS", "CASE", "RUB", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.5f, 0.45f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "MOTORS SERVO (it starts, it stops; press = LOAD)") \
	X(MO_SHTR, "MO SHUTR", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "WIND", "GAP", "CASE", "CLOTH", "", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.4f, 0.55f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f), "MOTORS SHUTTER (mirror, curtain, curtain, mirror; press = WIND)") \
	X(MO_AIR, "MO AIR", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "PRESSURE", "WHISTLE", "CASE", "VALVE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.35f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MOTORS AIR (a valve that lets go; press = PRESSURE)")
#ifdef BOITES_CORPS
	void startMotors() {
		e[0] = 1.f;
		e[1] = e[2] = 0.f;
		hits = 0;
		next = 1;
		s[0] = s[1] = s[2] = s[3] = 0.f;
		w[6] = 1.f;  // how hard the next blow is
		if (kind == MO_STEP || kind == MO_PRNT)
			ph[0] = 1.f;  // (relecture) the first step at the hit, not one period later
	}
	float motorLen() const {
		static const float len[7] = {0.17f, 0.4f, 0.05f, 0.14f, 0.32f, 0.09f, 0.3f};
		return len[kind - MO_STEP] * expo(0.25f, 5.f, p[1]) * (kind == MO_RELY && p[1] < 0.45f ? 0.25f + 1.6666667f * p[1] : 1.f);
	}
	void tickMotors() {
		static const float ratio[8] = {1.f, 1.47f, 2.09f, 2.56f, 3.39f, 4.1f, 5.3f, 6.63f};
		const float len = motorLen(), t = age * dt;
		// The box: eight modes, high and short in a tin, low and long in a cabinet; the plunger's first is its note.
		const bool tin = kind == MO_RELY || kind == MO_PRNT || kind == MO_SHTR || kind == MO_AIR;
		const float box = (tin ? 1500.f : 420.f) * std::exp2(1.6f - 3.2f * p[4]) * (kPitch[kind].semis > 0.f ? 1.f : tuneBy(24.f));
		for (int i = 0; i < 8; i++) {
			const float at = kind == MO_THNK ? (i == 0 ? hz : hz * (1.f + (ratio[i] - 1.f) * mix(3.4f, 1.1f, p[4]))) : box * ratio[i];
			const float ring = kind == MO_THNK ? len * (i == 0 ? 1.f : 0.4f / (1.f + 0.4f * i)) : (kind == MO_RELY || kind == MO_SHTR ? 0.8f * (kind == MO_RELY ? len : 0.55f * len) : tin ? 0.045f : 0.07f) * (0.6f + 1.4f * p[4]) / (1.f + 0.25f * i);
			m[i].tune(at, ring, sr);
		}
		k[0] = fall(kind == MO_AIR ? len : tin ? len : 0.02f);
		k[1] = fall(0.0035f);
		k[2] = fall(0.03f);
		w[1] = len;
		switch (kind) {
			case MO_STEP: {
				// SLEW: a motor cannot start at once; it cannot stop at once either.
				const float up = 0.002f + 0.11f * p[3], left = len - t;
				float v = 1.f - std::exp(-t / (0.3f * up));
				if (left < up)
					v *= left > 0.f ? 0.25f + 0.75f * left / up : 0.25f;
				w[0] = hz * (p[3] < 0.01f ? 1.f : mix(1.f, v, sat01(4.f * p[3]))) * dt;
				tank[0].tune(hz * 2.5f + 130.f, 0.018f, sr);  // the rotor goes past its step and comes back
				f[0].set(expo(1200.f, 9000.f, p[2]), 0.7f, sr);
				break;
			}
			case MO_PRNT:
				w[0] = expo(70.f, 900.f, p[2]) * dt;
				f[0].set(4200.f * tuneBy(12.f), 1.1f, sr);
				break;
			case MO_SRVO: {
				const float x = t / len, run = x < 0.25f ? x / 0.25f : x < 0.7f ? 1.f : x < 1.f ? (1.f - x) / 0.3f : 0.f;
				w[0] = 190.f * tuneBy(24.f) * (0.12f + run * (1.f - 0.35f * p[2])) * dt;
				w[2] = run;
				if (x >= 1.f)
					e[0] = 0.f;
				f[0].set(3000.f, 0.8f, sr);
				break;
			}
			case MO_AIR: {
				const float hole = 5200.f * tuneBy(24.f) * (0.55f + 0.7f * p[2]) * (0.6f + 0.4f * e[0]);
				f[0].set(hole, 0.7f + 14.f * p[3] * p[3], sr);
				f[1].set(1200.f, 0.7f, sr);
				break;
			}
			default: f[0].set(kind == MO_SHTR ? 2600.f * tuneBy(12.f) : 5200.f * tuneBy(12.f), 0.8f, sr);
		}
	}
	/// A blow on the box: the modes, the more the harder.
	void knock(float hard, float bright) {
		static const float place[8] = {1.f, 0.7f, -0.8f, 0.55f, 0.6f, -0.45f, 0.4f, -0.35f};
		float x = hard;
		for (int i = 0; i < 8; i++) {
			m[i].re += x * place[i];
			x *= bright;
		}
	}
	float runMotors() {
		const float n = white(), amp = 0.25f + 0.75f * vel, t = age * dt;
		float y = 0.f, boxed = 0.f;
		switch (kind) {
			case MO_STEP: {
				const bool on = t < w[1];
				ph[0] += w[0];
				if (ph[0] >= 1.f) {
					ph[0] -= 1.f;
					if (on) {
						// One coil after the other: no two steps are the same, ROUGH says how much.
						hits = 0;
						next = (next + 1) & 3;
						const float uneven = 1.f + 0.5f * p[2] * (next == 0 ? 1.f : next == 2 ? -0.6f : 0.1f);
						tank[0].re += uneven;
						knock((0.12f + 0.3f * p[2]) * uneven, 0.6f + 0.35f * p[2]);
						e[1] = 1.f;
					}
				}
				y = 0.9f * tank[0].run(0.f) + p[5] * (0.15f * (on ? 1.f : 0.f) + 0.5f * e[1]) * n;
				f[0].run(y);
				y = f[0].lp;
				e[0] = on ? 1.f : 0.f;
				break;
			}
			case MO_THNK:
				if (next > 0 && --next <= 0 && hits < 6) {
					knock(w[6], 0.35f + 0.55f * p[2]);
					e[1] = e[2] = w[6];
					hits++;
					// Each bounce comes sooner and weaker.
					const float back = 0.75f * p[3];
					w[6] *= back;
					next = w[6] > 0.03f ? static_cast<int>(0.085f * w[6] / 0.75f * sr) + 1 : 0;
				}
				f[0].run(n);
				y = 0.8f * p[2] * e[1] * f[0].hp + 2.4f * p[5] * e[2] * f[0].bp;  // RUB: the plunger scrapes its tube
				if (next <= 0 || hits >= 6)
					hits = 0, next = 0, e[0] = 0.f;
				break;
			case MO_RELY: {
				if (next > 0 && --next <= 0) {
					const int bounces = 1 + static_cast<int>(5.99f * p[2]);
					const bool second = hits > bounces;
					const int i = second ? hits - bounces - 1 : hits;
					knock((second ? 0.7f : 1.f) / (1.f + 0.7f * i), 0.93f);
					e[1] = (second ? 0.6f : 1.f) / (1.f + 0.7f * i);
					e[2] = e[1];
					hits++;
					const bool pause = hits == bounces + 1, done = hits > 2 * bounces + 1;
					next = done ? 0 : pause ? static_cast<int>(expo(0.012f, 0.16f, p[3]) * sr) : 1 + static_cast<int>((0.0007f + 0.0011f * (rnd.next() + 1.f)) * sr);
				}
				f[0].run(n);
				y = e[1] * (p[5] < 0.3f ? 2.3333333f * p[5] : 0.1f + 2.f * p[5]) * f[0].hp + 3.5f * p[5] * e[2] * f[0].bp;  // SPARK: the arc hisses on after the contact
				if (next <= 0)
					hits = 0, e[0] = 0.f;
				break;
			}
			case MO_PRNT: {
				const bool on = t < w[1];
				ph[0] += w[0];
				if (ph[0] >= 1.f) {
					ph[0] -= 1.f;
					// A column of dots: some needles strike, others not (INK).
					if (on && (age == 0 || 0.5f + 0.5f * rnd.next() < 0.15f + 0.85f * p[3])) {
						const float hard = 0.5f + 0.25f * (rnd.next() + 1.f);
						knock(0.75f * hard, 0.9f);
						e[1] = hard;
					}
				}
				f[0].run(n);
				y = e[1] * (0.3f + 1.6f * p[5]) * (f[0].bp + 0.4f * f[0].hp) + (on ? 0.1f * p[5] * f[0].bp : 0.f);
				e[0] = on ? 1.f : 0.f;
				break;
			}
			case MO_SRVO: {
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				ph[1] += w[0] * 11.f;
				ph[1] -= std::floor(ph[1]);
				// The brushes, the teeth, and the teeth once a turn.
				const float brush = tanhF((2.f + 5.f * p[2]) * (sine(ph[0]) + 0.5f * sine(3.f * ph[0] + 0.1f)));
				const float teeth = (0.6f + 0.4f * sine(ph[0])) * tri(ph[1]);
				f[0].run(n);
				y = 0.55f * w[2] * (0.45f * brush + 1.1f * p[3] * teeth + 1.1f * p[5] * (0.5f + 0.5f * sine(2.f * ph[0])) * f[0].bp);
				boxed = 2400.f * dt * y;
				break;
			}
			case MO_SHTR: {
				if (next > 0 && --next <= 0) {
					static const float hard[4] = {1.f, 0.55f, 0.7f, 0.9f}, gap[4] = {0.013f, 0.016f, 0.034f, 0.f};
					knock(0.8f * hard[hits], 0.75f);
					e[1] = hard[hits];
					e[2] = hard[hits];
					next = hits < 3 ? 1 + static_cast<int>(gap[hits] * expo(0.35f, 5.f, p[3]) * sr) : 0;
					hits++;
				}
				f[0].run(n);
				y = (0.1f + 7.f * p[5]) * e[2] * f[0].bp + (0.2f + 1.2f * p[5]) * e[1] * f[0].hp;
				if (next <= 0) {
					// WIND: the film goes on by one, a ratchet.
					ph[2] += 95.f * dt;
					const float since = (static_cast<float>(age) - s[3]) * dt;
					if (s[3] == 0.f)
						s[3] = static_cast<float>(age);
					else if (ph[2] >= 1.f) {
						ph[2] -= 1.f;
						if (since > 0.02f && since < 0.02f + 0.22f * p[2]) {
							knock(0.4f, 0.9f);
							e[1] = 0.5f;
						}
					}
					if (since > 0.03f + 0.22f * p[2])
						hits = 0, e[0] = 0.f;
				}
				break;
			}
			default: {
				const float opening = t < 0.004f ? t / 0.004f : 1.f;
				f[0].run(n);
				f[1].run(f[0].hp + 1.4f * (0.4f + 0.6f * f[0].k) * f[0].bp);
				y = opening * (0.35f * e[0] + 0.65f * e[0] * e[0]) * f[1].hp;
				if (age == 0) {
					knock(1.3f * p[5], 0.85f);
					e[1] = p[5];
				}
				y += 0.8f * e[1] * n;
			}
		}
		float ring = 0.f;
		for (int i = 0; i < 8; i++)
			ring += m[i].run(boxed);
		if (kind != MO_STEP && kind != MO_THNK && kind != MO_SRVO && kind != MO_PRNT && kind != MO_RELY && kind != MO_SHTR)
			e[0] *= k[0];
		e[1] *= k[1];
		e[2] *= k[2];
		if (e[1] < 1e-4f)
			e[1] = 0.f;
		return amp * (y + (kind == MO_THNK ? 0.8f : kind == MO_STEP ? 0.9f : 0.55f) * ring);
	}
#endif
