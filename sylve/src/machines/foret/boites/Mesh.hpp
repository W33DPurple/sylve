// FORÊT — MESH: a skin and a sheet of metal, computed point by point (lot 2512c). Read INSIDE boites::Voice.
// Sources [MESH] (ref/moteurs/mesh/SOURCES.md): S. Bilbao, "Numerical Sound Synthesis" and his pages on plates and
// cymbals: finite differences keep every mode up to nearly the top of the hearing; the tension grows with the
// amplitude (Berger's law, the simplest of the ones he gives) and that is what makes a tom fall in pitch and a gong
// bloom. The scheme is the plain explicit one, written here from the equation (none of his code read).
//   208 points (16 by 13), edges held. A membrane (STIFF 0) and a plate (STIFF 1) in one equation, TUNE exact at
//   any mix. STICK: how hard, how short; PLACE: where, from the middle to the rim; TENSION: how much a loud stroke
//   stretches it. Struck again it RINGS ON: the second stroke falls on a skin that moves. (est.): the losses, the
//   wires of RATTLE (a noise the movement opens), the shake of the sheet.
#define MS_NOMS ("TUNE", "DECAY", "STICK", "PLACE", "STIFF", "TENSION", "DAMP", "RATTLE", "", "")
#define BOITE_MESH(X) \
	X(MS_KICK, "MS KICK", V_KICK, 51.9131f, 14.f, 1.f, MS_NOMS, \
	  (0.5f, 0.45f, 0.35f, 0.2f, 0.f, 0.6f, 0.6f, 0.f, 0.5f, 0.5f), "MESH KICK (a skin of 208 points; press = STICK)") \
	X(MS_TOM, "MS TOM", V_TOM, 98.f, 18.f, 1.f, MS_NOMS, \
	  (0.5f, 0.5f, 0.45f, 0.45f, 0.f, 0.45f, 0.5f, 0.f, 0.5f, 0.5f), "MESH TOM (press = STICK)") \
	X(MS_HAND, "MS HAND", V_HAND, 164.8138f, 18.f, 1.f, MS_NOMS, \
	  (0.5f, 0.45f, 0.6f, 0.75f, 0.25f, 0.25f, 0.35f, 0.f, 0.5f, 0.5f), "MESH HAND DRUM (press = STICK)") \
	X(MS_SNR, "MS SNARE", V_SNARE, 185.f, 18.f, 1.f, MS_NOMS, \
	  (0.5f, 0.4f, 0.8f, 0.4f, 0.1f, 0.3f, 0.45f, 0.65f, 0.5f, 0.5f), "MESH SNARE (wires the skin shakes; press = STICK)") \
	X(MS_GONG, "MS GONG", V_METAL, 62.f, 12.f, 1.f, MS_NOMS, \
	  (0.5f, 0.55f, 0.3f, 0.4f, 0.75f, 0.6f, 0.35f, 0.f, 0.5f, 0.5f), "MESH GONG (press = STICK)") \
	X(MS_CYM, "MS CYM", V_CYMBAL, 0.f, 0.f, 1.f, MS_NOMS, \
	  (0.5f, 0.5f, 0.85f, 0.75f, 0.95f, 0.35f, 0.3f, 0.15f, 0.5f, 0.5f), "MESH CYMBAL (press = STICK)") \
	X(MS_SHET, "MS SHEET", V_FX, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SHAKE", "PLACE", "STIFF", "TENSION", "DAMP", "RATTLE", "", ""), \
	  (0.5f, 0.6f, 0.45f, 0.6f, 0.7f, 0.7f, 0.4f, 0.1f, 0.5f, 0.5f), "MESH THUNDER SHEET (a sheet shaken by its edge; press = SHAKE)")
#ifdef BOITES_CORPS
	static constexpr int kMx = 16, kMy = 13, kMs = kMx + 2, kMn = kMs * (kMy + 2);  // with their edges: 270
	// line: the sheet now, before, its curvature now, before; the four trade places.
	void startMesh() {
		if (meshOf != kind) {
			for (float& x : line)
				x = 0.f;
			meshAt = 0;
			meshOf = kind;
			meshE = 0.f;
		}
		e[0] = 1.f;
		e[1] = 1.f;
		// The place: from the middle to the rim, along no line of symmetry; three points by three.
		const float px = 0.5f - 0.41f * p[3], py = 0.5f - 0.36f * p[3];
		const int ix = 1 + static_cast<int>(px * (kMx - 1)), iy = 1 + static_cast<int>(py * (kMy - 1));
		pos = iy * kMs + ix;
		s[0] = 0.f;
	}
	void tickMesh() {
		static const float t60[7] = {0.55f, 0.75f, 0.5f, 0.4f, 4.5f, 2.6f, 3.2f};
		const float t = t60[kind - MS_KICK] * expo(0.2f, 4.f, p[1]);
		const float base = kind == MS_CYM ? 74.f * tuneBy(10.f) : kind == MS_SHET ? 34.f * tuneBy(18.f) : hz;
		constexpr float q = 0.0341f + 0.0503f;  // the first mode's: 4 sin2(pi / 34) + 4 sin2(pi / 28)
		const float half = sine(0.5f * (base * dt > 0.2f ? 0.2f : base * dt)), K = 4.f * half * half;
		const float stiff = p[4] * p[4] * p[4];
		float A = (1.f - stiff) * K / q, B = stiff * K / (q * q);
		// The losses: all of it, then more for the high modes.
		const float a = 6.9077553f * dt / t, more = expo(1.5f, 260.f, p[6]);
		float D = a * (more - 1.f) * 0.25f;
		D = D > 0.05f ? 0.05f : D;
		const float S = a - 0.5f * D * q;
		const float room = 3.7f - 16.f * D, need = 8.f * A + 64.f * B;
		if (need > room) {
			A *= room / need;
			B *= room / need;
		}
		w[0] = A;
		w[1] = B;
		w[2] = D;
		w[3] = 1.f / (1.f + (S > 0.f ? S : 0.f));
		w[4] = 1.f - (S > 0.f ? S : 0.f);
		w[5] = 3.4f * p[5] * std::sqrt(p[5]) * K / (0.25f * q * q);           // the tension a movement of one adds
		w[6] = (room - 8.f * A - 64.f * B) / 8.f;                 // how much of it the scheme may take
		w[6] = w[6] > 0.f ? w[6] : 0.f;
		// The stick: from a soft mallet to a hard tip.
		const float touch = kind == MS_SHET ? 0.16f : expo(0.009f, 0.0003f, p[2]);
		k[1] = touch * sr;
		k[2] = 2.f * half * 13.f / (kind == MS_SHET ? std::sqrt(k[1]) * 0.55f : 0.5f * k[1]);
		g[0] = expo(0.004f, 0.35f, p[2]);  // how fast the hand changes its mind
		g[1] = 0.35f / std::sqrt(g[0]);
		f[0].set(2600.f, 0.6f, sr);
		f[1].set(kind == MS_CYM ? 380.f : 18.f, 0.7f, sr);
		s[1] = 1.f / (half > 1e-5f ? 2.f * half : 2e-5f);
	}
	float runMesh() {
		float* u = line + (meshAt & 1 ? kMn : 0);
		float* old = line + (meshAt & 1 ? 0 : kMn);
		float* L = line + 2 * kMn + (meshAt & 1 ? kMn : 0);
		float* Lo = line + 2 * kMn + (meshAt & 1 ? 0 : kMn);
		// The curvature, and how far the whole is stretched.
		float stretch = 0.f;
		for (int j = 1; j <= kMy; j++) {
			const float* c = u + j * kMs;
			float* o = L + j * kMs;
			float sum = 0.f;
			for (int i = 1; i <= kMx; i++) {
				o[i] = c[i - 1] + c[i + 1] + c[i - kMs] + c[i + kMs] - 4.f * c[i];
				sum -= c[i] * o[i];
			}
			stretch += sum;
		}
		meshE = stretch / static_cast<float>(kMx * kMy);
		float more = w[5] * meshE;
		more = more > w[6] ? w[6] : (more > 0.f ? more : 0.f);
		const float A = w[0] + more, B = w[1], D = w[2], in = w[3], keep = w[4];
		for (int j = 1; j <= kMy; j++) {
			const float *c = u + j * kMs, *l = L + j * kMs, *lo = Lo + j * kMs;
			float* o = old + j * kMs;
			for (int i = 1; i <= kMx; i++) {
				const float LL = l[i - 1] + l[i + 1] + l[i - kMs] + l[i + kMs] - 4.f * l[i];
				o[i] = in * (2.f * c[i] - keep * o[i] + A * l[i] - B * LL + D * (l[i] - lo[i]));
			}
		}
		if (static_cast<float>(age) < k[1]) {
			const float turnAt = static_cast<float>(age) / k[1];
			float push = k[2] * (0.25f + 0.75f * vel) * 0.5f * (1.f - sine(turnAt + 0.25f));
			if (kind == MS_SHET) {  // the hand shakes it: a push that comes and goes, faster with SHAKE
				s[0] += (rnd.next() - s[0]) * g[0];
				push *= g[1] * s[0];
			}
			float* o = old + pos;
			o[0] += push;
			const float beside = 0.5f * push, corner = 0.25f * push;
			o[-1] += beside, o[1] += beside, o[-kMs] += beside, o[kMs] += beside;
			o[-kMs - 1] += corner, o[-kMs + 1] += corner, o[kMs - 1] += corner, o[kMs + 1] += corner;
			for (int i = 0; i < kMs; i++)  // the edges do not move
				old[i] = old[kMn - kMs + i] = 0.f;
			for (int j = 1; j <= kMy; j++)
				old[j * kMs] = old[j * kMs + kMs - 1] = 0.f;
		}
		const float tip = kind != MS_SHET && static_cast<float>(age) < k[1] ? 0.5f * (1.f - sine(static_cast<float>(age) / k[1] + 0.25f)) * white() : 0.f;
		constexpr int ear = 5 * kMs + 6, ear2 = 9 * kMs + 11;
		const float at = 0.6f * old[ear] + 0.4f * old[ear2], speed = (at - 0.6f * u[ear] - 0.4f * u[ear2]) * s[1];
		meshAt ^= 1;
		// A skin is heard by where it is and how fast it goes, a sheet by its speed.
		const float metal = kind >= MS_GONG ? 0.85f : 0.3f;
		float y = mix(1.4f * at, speed, metal);
		if (p[7] > 0.001f) {
			const float m = std::fabs(speed) > 1.5f ? 1.5f : std::fabs(speed);
			f[0].run(white() * m);
			y += 1.7f * p[7] * (kind >= MS_GONG ? 0.45f : 1.f) * (f[0].hp + 0.7f * f[0].bp);
		}
		y += (0.05f + 0.9f * p[2] * p[2]) * (0.25f + 0.75f * vel) * tip;  // the stick itself
		f[1].run(y);
		y = f[1].hp;
		e[0] = std::fabs(y) > 3e-5f || meshE > 1e-10f ? 1.f : 0.f;
		e[1] = 0.f;
		return y;
	}
#endif
