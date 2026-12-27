// FORÊT — PREPARED: a piano with things between its strings (lot 2612). Read INSIDE boites::Voice (Boites.hpp).
// Sources [PREPARED] (ref/moteurs/prepared/SOURCES.md): screws, bolts, nuts, rubber, plastic, paper and felt go between or
// under the strings, at a measured place of their length; the result is percussive in the low register. The physics, exact:
// a string of length 1 with a mass of mu times its own at p has the modes sin k = mu k sin(kp) sin(k(1 - p)); each falls
// between two modes of the bare string (Rayleigh), so the harmonics leave their places one by one, that is the gong of a bolt.
// A rubber takes from each mode what that mode moves under it, sin2(kp): the modes that have a node there go on alone.
// A nut that is loose is a mass that falls back on the string and is thrown up again. (est.): the masses, the gravity that
// stands for the thread, the hammer, the soundboard, what a paper does.
//   WEIGHT  the bolt, from none to three times the string;  PLACE  where, from the end to the middle;
//   RATTLE  the loose nut;                                  RUBBER  how much is stifled;
//   HARD    the hammer;                                     BOARD   the wood under it.
#define BOITE_PREPARED(X) \
	X(PRP_LOW, "PR LOW", V_KICK, 48.9994f, 18.f, 1.f, ("TUNE", "DECAY", "WEIGHT", "PLACE", "RUBBER", "HARD", "BOARD", "", "", ""), \
	  (0.5f, 0.45f, 0.25f, 0.25f, 0.45f, 0.35f, 0.6f, 0.5f, 0.5f, 0.5f), "PREPARED LOW (the lowest string, a bolt and an eraser; press = WEIGHT)") \
	X(PRP_BOLT, "PR BOLT", V_METAL, 130.8128f, 24.f, 1.f, ("TUNE", "DECAY", "WEIGHT", "PLACE", "RATTLE", "HARD", "TWIN", "", "", ""), \
	  (0.5f, 0.55f, 0.5f, 0.35f, 0.15f, 0.55f, 0.35f, 0.5f, 0.5f, 0.5f), "PREPARED BOLT (a string that became a gong; press = WEIGHT)") \
	X(PRP_NUT, "PR NUT", V_TAMB, 261.6256f, 24.f, 1.f, ("TUNE", "DECAY", "RATTLE", "LOOSE", "WEIGHT", "PLACE", "HARD", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.5f, 0.3f, 0.3f, 0.6f, 0.5f, 0.5f, 0.5f), "PREPARED NUT (a loose nut dances on the string; press = RATTLE)") \
	X(PRP_MUTE, "PR MUTE", V_TOM, 110.f, 24.f, 1.f, ("TUNE", "DECAY", "RUBBER", "PLACE", "HARD", "BOARD", "", "", "", ""), \
	  (0.5f, 0.45f, 0.6f, 0.45f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "PREPARED MUTE (an eraser between the strings; press = RUBBER)") \
	X(PRP_COIN, "PR COIN", V_CLAVE, 987.7666f, 24.f, 1.f, ("TUNE", "DECAY", "RATTLE", "LOOSE", "COIN", "HARD", "", "", "", ""), \
	  (0.5f, 0.4f, 0.5f, 0.6f, 0.5f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f), "PREPARED COIN (a coin laid on the high strings; press = RATTLE)") \
	X(PRP_PAPR, "PR PAPER", V_SNARE, 164.8138f, 24.f, 1.f, ("TUNE", "DECAY", "PAPER", "WEIGHT", "PLACE", "HARD", "BOARD", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.2f, 0.3f, 0.6f, 0.4f, 0.5f, 0.5f, 0.5f), "PREPARED PAPER (a sheet woven through the strings; press = PAPER)") \
	X(PRP_NAIL, "PR NAIL", V_FX, 65.4064f, 24.f, 1.f, ("TUNE", "DECAY", "SPEED", "RUSH", "RUBBER", "METAL", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.6f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "PREPARED NAIL (a nail along the winding of a string; press = SPEED)") \
	X(PRP_CASE, "PR CASE", V_WOOD, 146.8324f, 24.f, 1.f, ("TUNE", "DECAY", "HARD", "PEDAL", "WOOD", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "PREPARED CASE (a knuckle on the lid, the pedal down; press = HARD)")
#ifdef BOITES_CORPS
	/// Mode `n` (0 = the first) of a string that carries `mu` at `at`, in harmonics of the bare string.
	static float loadedMode(int n, float mu, float at) {
		if (mu < 1e-3f)
			return static_cast<float>(n + 1);
		float lo = static_cast<float>(n) + 0.0005f, hi = static_cast<float>(n + 1);  // k / pi
		const float sign = n & 1 ? -1.f : 1.f;
		for (int i = 0; i < 11; i++) {
			const float q = 0.5f * (lo + hi);
			const float f = sine(0.5f * q) - mu * 3.1415927f * q * sine(0.5f * q * at) * sine(0.5f * q * (1.f - at));
			(f * sign > 0.f ? lo : hi) = q;
		}
		return 0.5f * (lo + hi);
	}
	void preparation() {
		auto weight = [](float x) { return 3.f * x * x; };
		auto place = [](float x) { return 0.04f + 0.46f * x; };
		w[0] = w[2] = 0.f;  // the mass, the rubber
		w[1] = 0.3f;        // where
		switch (kind) {
			case PRP_LOW: w[0] = weight(p[2]), w[1] = place(p[3]), w[2] = p[4]; break;
			case PRP_BOLT: w[0] = weight(p[2]), w[1] = place(p[3]); break;
			case PRP_NUT: w[0] = weight(p[4]), w[1] = place(p[5]); break;
			case PRP_MUTE: w[2] = p[2], w[1] = place(p[3]); break;
			case PRP_PAPR: w[0] = weight(p[3]), w[1] = place(p[4]); break;
			case PRP_NAIL: w[2] = p[4], w[1] = 0.21f; break;
			default: break;
		}
	}
	/// How many of the eight resonators are the string's; the others are the coin's, the twin's or the wood's.
	int stringModes() const { return kind == PRP_COIN ? 4 : kind == PRP_BOLT ? 6 : kind == PRP_CASE ? 0 : 8; }
	void startPrepared() {
		preparation();
		const int n = stringModes();
		e[0] = e[1] = 1.f;
		pos = 0;
		s[2] = s[3] = s[4] = 0.f;  // s[4]: where the string was (its modes start again at rest)
		next = kind == PRP_NAIL ? 1 : 0;
		const float hard = kind == PRP_CASE ? p[2] : kind == PRP_MUTE ? p[4] : p[kind == PRP_NUT ? 6 : 5];
		const float hit = 0.35f + 0.65f * vel, top = expo(1.3f, 24.f, sat01(0.72f * hard + 0.28f * vel));
		for (int i = 0; i < n; i++)
			g[i] = loadedMode(i, w[0], w[1]);
		if (kind == PRP_NAIL)
			return;
		if (kind == PRP_CASE) {
			for (int i = 0; i < 4; i++)
				m[i].re += 0.6f * hit * (i ? (0.15f + hard) / (1.f + (1.f - hard) * 1.6f * i) : 1.f);
			for (int i = 4; i < 8; i++)
				m[i].re += 0.22f * hit * p[3];
			return;
		}
		for (int i = 0; i < n; i++) {
			const float r = g[i];
			m[i].re += 0.4f * hit * sine(0.5f * r * 0.13f) / (1.f + r * r / (top * top)) * (i ? 1.f : 1.3f);
		}
		if (kind == PRP_BOLT)
			for (int i = 6; i < 8; i++)
				m[i].re += 0.8f * p[6] * hit * (i == 6 ? 0.6f : 0.35f);
	}
	void tickPrepared() {
		static const float longest[8] = {2.2f, 7.f, 4.5f, 2.f, 2.4f, 3.f, 3.5f, 0.45f}, shortest[8] = {0.12f, 0.25f, 0.12f, 0.06f, 0.06f, 0.1f, 0.15f, 0.04f};
		const int v = kind - PRP_LOW, n = stringModes();
		const float t = expo(shortest[v], longest[v], p[1]);
		preparation();
		if (n && !fresh) {  // a mode a tick follows the hand
			const int i = (age / kTick) % n;
			g[i] = loadedMode(i, w[0], w[1]);
		}
		const float stiff = kind == PRP_LOW ? 0.0011f : 0.0004f;
		for (int i = 0; i < n; i++) {
			if (!fresh && m[i].power() < 1e-12f && kind != PRP_NAIL)
				continue;
			const float r = g[i], under = sine(0.5f * r * w[1]);
			const float t60 = t / (1.f + 0.22f * (r - 1.f) + w[2] * w[2] * (14.f * under * under + 1.5f));
			m[i].tune(hz * r * std::sqrt((1.f + stiff * r * r) / (1.f + stiff)), t60, sr);
		}
		if (kind == PRP_BOLT) {  // the string beside it, that nobody prepared
			m[6].tune(hz * 1.0012f, 0.8f * t, sr);
			m[7].tune(hz * 2.003f, 0.5f * t, sr);
		}
		else if (kind == PRP_COIN) {
			static const float r[4] = {1.f, 1.52f, 2.31f, 2.87f};
			for (int i = 0; i < 4; i++)
				m[4 + i].tune(expo(2600.f, 6200.f, p[4]) * r[i], 0.05f + 0.12f * p[1], sr);
		}
		else if (kind == PRP_CASE) {
			static const float r[8] = {1.f, 1.58f, 2.27f, 3.41f, 2.f, 2.997f, 4.493f, 5.993f};
			for (int i = 0; i < 4; i++)
				m[i].tune(hz * r[i] * (1.f + 1.3f * p[4] * (r[i] - 1.f)), t / (1.f + 0.3f * i), sr);
			for (int i = 4; i < 8; i++)
				m[i].tune(hz * r[i], expo(0.6f, 6.f, p[3]) * (0.4f + 0.6f * p[1]), sr);
		}
		k[0] = fall(t);
		const float wood = kind == PRP_LOW || kind == PRP_PAPR ? p[6] : kind == PRP_MUTE ? p[5] : 0.f;  // BOARD, longer as it is louder
		k[1] = fall((kind == PRP_LOW ? 0.07f : 0.045f) + 0.3f * wood);
		f[1].set(kind == PRP_COIN ? 7400.f : kind == PRP_NAIL ? expo(1700.f, 5200.f, p[5]) : 3900.f, kind == PRP_PAPR ? 0.7f : 5.f, sr);
		f[2].set(kind == PRP_LOW ? 150.f : kind == PRP_CASE ? 260.f * fexp2(2.5f * p[2]) : 290.f, 1.1f, sr);
		// The nut: what stands for the thread's spring, in g; and how much of the string's travel it sees.
		const float loose = kind == PRP_NUT || kind == PRP_COIN ? p[3] : 0.5f;
		w[3] = expo(1.6e6f, 2.4e4f, loose) * dt * dt;
		w[4] = kind == PRP_NUT || kind == PRP_COIN ? p[2] : kind == PRP_BOLT ? p[4] : 0.f;
		if (kind == PRP_NAIL) {
			w[5] = expo(24.f, 420.f, p[2]) * fexp2(4.f * (p[3] - 0.4f) * (1.f - e[0]));
			w[6] = 1.f - std::exp(-dt / 0.004f);
		}
	}
	/// The loose nut against a string at `y`: what the shock gives, 0 between two shocks.
	float nut(float y) {
		const float speed = y - s[4];
		s[4] = y;
		s[3] -= w[3];
		s[2] += s[3];
		if (s[2] > y)
			return 0.f;
		const float shock = speed - s[3];
		s[2] = y;
		if (shock < 4.f * w[3]) {  // it lies on the string
			s[3] = speed;
			return 0.f;
		}
		s[3] = speed + 0.55f * shock;
		return shock * sr * 1.6e-4f;  // the speed, the same at any rate
	}
	float runPrepared() {
		const float hit = 0.35f + 0.65f * vel, n = white();
		if (kind == PRP_NAIL) {
			// Each turn of the winding is a small hammer; the nail also squeaks along the string.
			ph[0] += w[5] * dt;
			const bool tick = ph[0] >= 1.f && e[0] > 0.004f;
			if (ph[0] >= 1.f)
				ph[0] -= 1.f;
			float blow = 0.f;
			if (tick || age == 0) {
				blow = hit * (0.7f + 0.3f * rnd.next()) * std::sqrt(e[0]);
				for (int i = 0; i < 8; i++)
					m[i].re += 0.16f * blow * sine(0.5f * g[i] * (0.08f + 0.4f * e[0])) / std::sqrt(g[i]);
				e[1] = 1.f;
			}
			f[1].run(blow * 3.f + 0.25f * n * e[1] * e[0]);
			const float y = rings() + (0.35f + 0.9f * p[5]) * f[1].bp;
			e[0] *= k[0];
			e[1] *= k[1];
			return y;
		}
		if (kind == PRP_CASE) {
			f[2].run(n * e[1]);
			const float y = rings() + hit * (0.35f + p[2]) * 0.8f * f[2].bp;
			e[0] *= k[0];
			e[1] *= k[1];
			return y;
		}
		float y = 0.f;
		const int count = stringModes();
		for (int i = 0; i < count; i++)
			y += m[i].run(0.f);
		float other = 0.f;
		for (int i = count; i < 8; i++)
			other += m[i].run(0.f);
		float buzz = 0.f;
		if (w[4] > 0.f) {
			const float shock = nut(y) * w[4];
			if (shock > 0.f) {
				const float x = shock > 0.8f ? 0.8f : shock;
				if (kind == PRP_COIN)
					for (int i = 4; i < 8; i++)
						m[i].re += 0.4f * x;
				else
					for (int i = 3; i < count; i++)
						m[i].re += 0.05f * x * e[0];  // the shock goes back into the string, less and less
				buzz = x;
			}
			f[1].run(5.f * buzz + 1.2f * buzz * n);
			y += (kind == PRP_NUT ? 1.5f : 0.9f) * f[1].bp;
		}
		if (kind == PRP_PAPR) {
			// The sheet touches when the string comes up: a noise in the shape of what goes over it.
			const float over = y > 0.f ? y : 0.f;
			f[1].run(n * over * (1.f + 3.5f * p[2]));
			y = y * (1.f - 0.45f * p[2]) + 2.6f * p[2] * (f[1].hp + 0.7f * f[1].bp);
		}
		if (kind == PRP_LOW || kind == PRP_MUTE || kind == PRP_PAPR) {
			f[2].run(n * e[1]);
			y += hit * p[kind == PRP_MUTE ? 5 : 6] * (kind == PRP_LOW ? 5.f : 3.2f) * (f[2].lp + 0.5f * f[2].bp);
		}
		e[0] *= k[0];
		e[1] *= k[1];
		return y + other;
	}
#endif
