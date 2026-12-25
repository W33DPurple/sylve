// FORÊT — RADIO: what is between the stations (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// Sources [RADIO] (ref/moteurs/radio/SOURCES.md): lightning, heard on very long waves, travels between the ground and the sky as in
// a pipe: nothing passes under the cut of the pipe, what is just over it arrives last (the tweek, a hook that
// ends near 1.7 kHz); some goes out along the field of the Earth and comes back as a whistle that falls, f = (D / t)2
// (the whistler), or as calls that climb (the dawn chorus); a spark transmitter sounds at its spark rate, 50 to 1000 a second;
// a radar of 1976 knocked ten times a second, each knock 31 signs of 100 microseconds (Duga); a frequency
// detector with no station gives a noise that rises with frequency, cut by the squelch. (est.): every level and time, the key's chirp.
//   STATIC  the storms that crackle under it;  BAND  the filter of the receiver, from wide to a slit.
#define BOITE_RADIO(X) \
	X(RAD_TWEK, "RD TWEEK", V_KICK, 48.9994f, 18.f, 1.f, ("TUNE", "DECAY", "HOOK", "MODES", "STATIC", "BAND", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.35f, 0.15f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO TWEEK (lightning in the pipe of the sky; press = HOOK)") \
	X(RAD_SPRK, "RD SPARK", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SPARKS", "GAP", "STATIC", "BAND", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.45f, 0.35f, 0.25f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO SPARK (a rotary gap; press = SPARKS)") \
	X(RAD_STAT, "RD STATC", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "STORM", "POPS", "HISS", "BAND", "", "", "", ""), \
	  (0.5f, 0.45f, 0.35f, 0.6f, 0.12f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO STATIC (press = STORM)") \
	X(RAD_SQLC, "RD SQULC", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HISS", "VOICES", "SHUT", "BAND", "", "", "", ""), \
	  (0.5f, 0.45f, 0.6f, 0.3f, 0.5f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO SQUELCH (the tail of a walkie-talkie; press = HISS)") \
	X(RAD_DUGA, "RD DUGA", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RATE", "KNOCKS", "STATIC", "BAND", "", "", "", ""), \
	  (0.5f, 0.45f, 0.55f, 0.35f, 0.2f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO WOODPECKER (a radar over the horizon; press = RATE)") \
	X(RAD_KEY, "RD KEY", V_CLAVE, 739.989f, 24.f, 1.f, ("TUNE", "LENGTH", "CHIRP", "DITS", "STATIC", "BAND", "", "", "", ""), \
	  (0.5f, 0.35f, 0.3f, 0.f, 0.15f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO KEY (a dot of Morse, its transmitter sags; press = CHIRP)") \
	X(RAD_HET, "RD HETER", V_BASS, 61.7354f, 30.f, 1.f, ("TUNE", "LENGTH", "SWOOP", "GRIND", "STATIC", "BAND", "", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.4f, 0.1f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO HETERODYNE (two stations meet, through zero; press = SWOOP)") \
	X(RAD_WHST, "RD WHSTL", V_FX, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "FALL", "NOSE", "STATIC", "BAND", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.3f, 0.25f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO WHISTLER (there and back round the Earth; press = FALL)") \
	X(RAD_DAWN, "RD DAWN", V_TONAL, 783.991f, 24.f, 1.f, ("TUNE", "LENGTH", "CLIMB", "CALLS", "STATIC", "BAND", "", "", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.35f, 0.15f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "RADIO DAWN CHORUS (calls that climb; press = CLIMB)")
#ifdef BOITES_CORPS
	void startRadio() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		next = 1;
		s[0] = s[1] = s[2] = 0.f;
		w[5] = 0.f;
		for (float& x : g)
			x = 0.f;
	}
	void tickRadio() {
		static const float len[9] = {0.42f, 0.2f, 0.17f, 0.21f, 0.05f, 0.075f, 0.34f, 0.8f, 0.3f};
		const float tl = len[kind - RAD_TWEK] * expo(0.25f, 4.f, p[1]), t = age * dt;
		const float shift = kPitch[kind].semis > 0.f ? 1.f : tuneBy(24.f);
		w[1] = tl;
		k[0] = fall(tl);
		k[1] = fall(kind == RAD_DUGA ? tl : 0.004f);
		k[2] = fall(kind == RAD_SQLC ? 0.07f : 0.02f);
		float mid = 1500.f * shift;
		switch (kind) {
			case RAD_TWEK: {
				// What is just over the cut comes last: f = fc / sqrt(1 - (T / (T + t))2), one hook a mode of the pipe.
				const float T = expo(0.0015f, 0.12f, p[2]), x = T / (T + t + 1e-5f);
				const float up = 1.f / std::sqrt(1.f - x * x);
				for (int i = 0; i < 3; i++) {
					float at = hz * (1.f + i) * up;
					at = at > 9000.f ? 9000.f : at;
					g[i] = at * dt;
				}
				mid = 900.f;
				break;
			}
			case RAD_SPRK:
				w[0] = expo(28.f, 900.f, p[2]) * shift * dt;
				w[2] = std::exp(-dt / expo(0.0001f, 0.004f, p[3]));
				mid = 1900.f * shift;
				f[0].set(2700.f * shift, 1.6f, sr);
				break;
			case RAD_STAT:
				f[0].set(2600.f * shift, 0.7f, sr);
				mid = 2600.f * shift;
				break;
			case RAD_SQLC:
				f[0].set(9000.f, 0.7f, sr);  // the deviation the detector still follows
				f[1].set(1500.f * shift * (1.f + 0.5f * sine(9.f * t)) * (1.f + 0.4f * sine(23.f * t + 0.3f)), 4.f, sr);
				mid = 2600.f * shift;
				break;
			case RAD_DUGA:
				w[0] = 1450.f * shift * dt;
				mid = 1450.f * shift;
				break;
			case RAD_KEY:
				// The supply sags under the key: the note is off at the start, and at each touch.
				w[0] = hz * (1.f + 0.8f * p[2] * e[2]) * dt;
				mid = hz;
				break;
			case RAD_HET:
				w[0] = hz * (1.f - 7.f * p[2] * p[2] * std::exp(-t / (0.05f * (0.3f + 1.7f * p[1])))) * dt;  // through zero and back up
				if (t < 0.5f * tl)
					k[0] = 1.f;  // it holds, then goes
				mid = 2.f * hz;
				break;
			case RAD_WHST: {
				const float D = expo(2.4f, 26.f, p[2]) * std::sqrt(shift) * std::sqrt(tl), at = (D / (t + 0.03f)) * (D / (t + 0.03f)) + 180.f * shift;
				const float nose = 2300.f * shift;
				f[0].set(at > 9000.f ? 9000.f : at, 24.f, sr);
				f[1].set(nose * (1.f + 3.f * t / tl), 24.f, sr);  // the other branch climbs away from the nose
				const float turnOf = nose * dt * (1.f + 3.f * t / tl);
				w[0] = (at > 9000.f ? 9000.f : at) * dt;
				w[2] = turnOf;
				w[3] = at < nose ? 1.f : 0.f;
				mid = 1600.f * shift;
				break;
			}
			default: {
				const int calls = 1 + static_cast<int>(3.99f * p[3]);
				const float each = tl / (1.f + 0.6f * (calls - 1));
				for (int i = 0; i < 4; i++) {
					const float x = (t - 0.6f * each * i) / each;
					const bool on = i < calls && x > 0.f && x < 1.f;
					const float from = i == 0 ? 1.f : i == 1 ? 1.335f : i == 2 ? 0.89f : 1.12f;
					g[i] = hz * from * std::exp2(2.2f * p[2] * (on ? x * x : 0.f)) * dt;
					g[4 + i] = on ? sine(0.5f * x) : 0.f;
				}
				e[0] = t < each * (1.f + 0.6f * (calls - 1)) ? 1.f : 0.f;
				mid = 1.6f * hz;
			}
		}
		f[2].set(mid, 0.5f + 9.f * p[5] * p[5], sr);
		f[3].set(2400.f, 0.7f, sr);
	}
	float runRadio() {
		const float n = white(), amp = 0.3f + 0.7f * vel, t = age * dt, tl = w[1];
		float y = 0.f, on = e[0];
		switch (kind) {
			case RAD_TWEK: {
				float a = 1.f;
				for (int i = 0; i < 3; i++) {
					ph[i] += g[i];
					ph[i] -= std::floor(ph[i]);
					y += a * sine(ph[i]);
					a = p[3] * (i ? 0.7f : 0.9f) * (0.4f * e[0] + 0.6f * e[0] * e[0]);
				}
				f[3].run(n);
				y = 0.9f * e[0] * y + (0.2f + 1.2f * p[4]) * e[1] * f[3].bp;
				break;
			}
			case RAD_SPRK: {
				ph[0] += w[0] * (1.f + 0.12f * n * p[4]);
				if (age == 0 || ph[0] >= 1.f) {
					ph[0] -= std::floor(ph[0]);
					s[0] = 0.75f + 0.25f * rnd.next();
				}
				f[0].run(s[0] * n);
				s[0] *= w[2];
				y = e[0] * (2.f * f[0].bp + 0.7f * s[0]);
				break;
			}
			case RAD_STAT: {
				if (due()) {
					e[1] = (0.25f + 0.75f * u01() * u01()) * e[0];
					w[6] = std::exp(-dt / (0.0002f + 0.016f * p[3] * p[3] * u01()));
					next = e[0] > 3e-3f ? secs(expo(0.022f, 0.0004f, p[2]) * 2.f * u01()) : 0;
				}
				f[0].run(n);
				y = 2.2f * e[1] * (0.6f * f[0].bp + f[0].lp + 0.5f * f[0].hp) + p[4]  /* a storm far away is heard from the lowest up */ * e[0] * (0.8f * f[0].hp + 0.3f * n);
				e[1] *= w[6] / k[1];
				break;
			}
			case RAD_SQLC: {
				const bool open = t < tl;
				w[5] += (open ? 1500.f : 2500.f) * dt * ((open ? 1.f : 0.f) - w[5]);
				// A detector of frequency: its noise is the slope of a noise, six decibels more an octave.
				f[0].run(n);
				const float rise = 0.6f * f[0].hp + 0.9f * f[0].bp;
				f[1].run(n);
				y = w[5] * ((0.1f + 0.9f * p[2]) * rise + 1.8f * p[3] * f[1].k * f[1].bp * 2.2f);
				if (!open && s[1] == 0.f) {
					s[1] = 1.f;
					e[2] = 1.f;  // the squelch shuts
				}
				if (s[1] == 0.f)
					e[2] = 0.f;
				f[3].run(n);
				y += 1.6f * p[4] * e[2] * e[2] * (f[3].bp + 0.5f * f[3].lp);
				e[0] = open || w[5] > 1e-4f ? 1.f : 0.f;
				break;
			}
			case RAD_DUGA: {
				if (due()) {
					const int knocks = 1 + static_cast<int>(7.99f * p[3]);
					e[1] = 1.f;
					s[0] = static_cast<float>(age);
					pos++;
					next = pos < knocks ? secs(1.f / expo(8.f, 120.f, p[2])) : 0;
				}
				// 31 signs of 100 microseconds turn the phase of the wave.
				const float since = (static_cast<float>(age) - s[0]) * dt;
				const int sign = static_cast<int>(since * 10000.f);
				static const uint32_t code = 0x4b3e3750u;  // a maximal sequence of 31
				const float flip = sign < 31 ? (code >> sign & 1u ? 1.f : -1.f) : 0.f;
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				s[1] += 18000.f * dt * (flip * (sign < 31 ? 1.f : 0.f) - s[1]);
				f[3].run(n);
				y = 1.3f * s[1] * sine(ph[0]) + 1.1f * e[1] * (0.4f + p[4]) * f[3].bp;
				e[0] = 0.f;
				break;
			}
			case RAD_KEY: {
				// One dot, or a letter: I, A, D, V (DITS).
				static const uint16_t say[5] = {0x1, 0x5, 0x1D, 0x57, 0x1D5};
				static const int long_[5] = {1, 3, 5, 7, 9};
				const int which = static_cast<int>(4.99f * p[3]), at = static_cast<int>(t / tl);
				const bool down = at < long_[which] && (say[which] >> at & 1u);
				if (down && s[1] == 0.f)
					e[2] = 1.f, e[1] = 1.f;
				s[1] = down ? 1.f : 0.f;
				s[0] += 700.f * dt * (s[1] - s[0]);
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				f[3].run(n);
				y = 0.95f * s[0] * sine(ph[0]) + (0.25f + p[2]) * 0.6f * e[1] * f[3].bp;
				on = s[0];
				e[0] = at < long_[which] || s[0] > 1e-4f ? 1.f : 0.f;
				break;
			}
			case RAD_HET: {
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				// The detector of a weak set bends: two carriers give the beat and its harmonics.
				const float sum = 1.f + p[3] * p[3] + 2.f * p[3] * sine(ph[0]), beat = std::sqrt(sum > 0.f ? sum : 0.f) - (1.f + 0.25f * p[3] * p[3]);
				y = e[0] * mix(0.95f * sine(ph[0]), 1.15f * beat / (0.05f + p[3]), p[3]);
				break;
			}
			case RAD_WHST: {
				f[0].run(n);
				f[1].run(n);
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				ph[1] += w[2];
				ph[1] -= std::floor(ph[1]);
				s[0] += 60.f * dt * (w[3] - s[0]);
				const float fade = t < 0.02f ? 50.f * t : 1.f;
				y = fade * e[0] * (3.2f * f[0].k * f[0].bp * 1.8f + 0.5f * sine(ph[0]) + 1.3f * p[3] * s[0] * (3.f * f[1].k * f[1].bp + 0.4f * sine(ph[1])));
				break;
			}
			default:
				for (int i = 0; i < 4; i++) {
					ph[i] += g[i];
					ph[i] -= std::floor(ph[i]);
					m[i].im += 400.f * dt * (g[4 + i] - m[i].im);
					y += (0.85f - 0.12f * i) * m[i].im * sine(ph[i] + 0.012f * n);
				}
		}
		// Between everything, the storms.
		if (kind != RAD_STAT && kind != RAD_SQLC && p[4] > 0.f) {
			if (rnd.next() > 1.f - 160.f * dt)
				s[3] = 0.4f + 0.6f * u01();
			f[3].run(n);
			y += p[4] * on * (1.7f * s[3] * f[3].bp + 0.12f * n);
			s[3] *= 1.f - 350.f * dt;
		}
		if (kind != RAD_SQLC && kind != RAD_DUGA && kind != RAD_KEY && kind != RAD_DAWN)
			e[0] *= k[0];
		e[1] *= k[1];
		e[2] *= k[2];
		if (kind != RAD_STAT && kind != RAD_DUGA)
			next = 0;
		hits = next > 0 ? 1 : 0;
		if (p[5] > 0.005f) {
			f[2].run(y);
			y = mix(y, (0.8f + 0.35f * std::sqrt(f[2].k)) * f[2].bp * (0.6f + 0.9f * p[5]), sat01(3.f * p[5]));
		}
		return amp * y;
	}
#endif
