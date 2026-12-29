// FORÊT — BENT: a sixteen-bit drum box whose memory was rewired (lot 2512c). Read INSIDE boites::Voice (Boites.hpp).
// After the circuit-bent Alesis HR-16s. Sources [BENT] (ref/moteurs/bent/SOURCES.md): two memories hold every sound,
// one after the other; the benders bring their pins to a patch bay; a wire between two address pins, or two data
// pins, gives another sound; a control of the master clock. Not one sample of the HR-16 is here: the words are
// formulas, 16 bits, the big gated rooms of 1987 (est.); so is the clock of 32 kHz, so are the wires chosen.
//   ADDR   a wire on the address pins: words are read twice, backwards by blocks, out of another sound;
//   DATA   a wire on the data pins: the value of each word is broken, not its place;
//   LOOP   the counter goes back before its end: a stutter, then a buzz that is a note;
//   BANK   where in the whole memory it starts: the drums that follow are read on.
#define BN_NOMS(corps) ("TUNE", "DECAY", "LOOP", corps, "ADDR", "DATA", "BANK", "TONE", "", "")
#define BOITE_BENT(X) \
	X(BN_BD, "BN KICK", V_KICK, 55.f, 24.f, 1.f, BN_NOMS("BEATER"), \
	  (0.5f, 0.6f, 0.f, 0.5f, 0.32f, 0.f, 0.f, 0.8f, 0.5f, 0.5f), "BENT KICK (the wires on ADDR and DATA; press = LOOP)") \
	X(BN_SD, "BN SNARE", V_SNARE, 185.f, 24.f, 1.f, BN_NOMS("WIRES"), \
	  (0.5f, 0.6f, 0.f, 0.55f, 0.57f, 0.f, 0.f, 0.85f, 0.5f, 0.5f), "BENT SNARE (press = LOOP)") \
	X(BN_CP, "BN CLAP", V_CLAP, 0.f, 0.f, 1.f, BN_NOMS("ROOM"), \
	  (0.5f, 0.6f, 0.f, 0.5f, 0.45f, 0.f, 0.f, 0.85f, 0.5f, 0.5f), "BENT CLAP (press = LOOP)") \
	X(BN_HH, "BN HAT", V_CH, 0.f, 0.f, 1.f, BN_NOMS("OPEN"), \
	  (0.5f, 0.55f, 0.f, 0.2f, 0.2f, 0.25f, 0.f, 0.95f, 0.5f, 0.5f), "BENT HAT (press = LOOP)") \
	X(BN_TM, "BN TOM", V_TOM, 98.f, 24.f, 1.f, BN_NOMS("SKIN"), \
	  (0.5f, 0.6f, 0.f, 0.5f, 0.7f, 0.f, 0.f, 0.8f, 0.5f, 0.5f), "BENT TOM (press = LOOP)") \
	X(BN_CR, "BN CRASH", V_CYMBAL, 0.f, 0.f, 1.f, BN_NOMS("METAL"), \
	  (0.5f, 0.6f, 0.f, 0.5f, 0.82f, 0.f, 0.f, 0.9f, 0.5f, 0.5f), "BENT CRASH (press = LOOP)") \
	X(BN_CB, "BN BELL", V_COWBELL, 540.f, 24.f, 1.f, BN_NOMS("CLANG"), \
	  (0.5f, 0.55f, 0.f, 0.5f, 0.f, 0.6f, 0.f, 0.85f, 0.5f, 0.5f), "BENT COWBELL (press = LOOP)")
#ifdef BOITES_CORPS
	static constexpr float kBentRate = 32000.f;
	static constexpr int kBankBits = 15, kBankWords = 1 << kBankBits;  // a second of each sound
	/// Word `n` of sound `bank` before the wires, -1 .. 1; `a` the control of the sound's body.
	static float bentWord(int bank, int n, float a) {
		const float t = static_cast<float>(n) / kBentRate;
		auto die = [](float at, float t60) { return at < 0.f ? 0.f : fexp2(-9.9657843f * at / t60); };
		auto dull = [&](int q) { return 0.5f * (hashNoise(q) + hashNoise(q - 1)); };
		// The room of the time: flat, then shut.
		auto room = [&](float len) { return t < len ? 1.f : die(t - len, 0.03f); };
		switch (bank) {
			case 0:
				return 0.8f * die(t, 0.5f) * sine(55.f * t + 0.9f * (1.f - die(t, 0.09f))) + a * (0.9f * die(t, 0.05f) * sine(2900.f * t) + 1.2f * die(t, 0.09f) * dull(n)) + 0.12f * room(0.17f) * dull(n + 911);
			case 1:
				return 0.5f * die(t, 0.16f) * (sine(185.f * t + 0.25f * (1.f - die(t, 0.03f))) + 0.6f * sine(331.f * t)) + a * 0.55f * die(t, 0.2f) * (hashNoise(n) - hashNoise(n - 1)) + 0.3f * room(0.23f) * dull(n + 337);
			case 2: {
				float y = 0.f;
				for (int i = 0; i < 3; i++)
					y += die(t - 0.0113f * i, i == 2 ? 0.09f : 0.012f) * dull(n + 4001 * i);
				return 0.7f * y + 0.45f * a * room(0.3f) * (1.f - die(t, 0.05f)) * dull(n + 77);
			}
			case 3: {
				static const float r[6] = {2043.f, 3121.f, 4219.f, 5477.f, 6791.f, 8513.f};
				float y = 0.f;
				for (float q : r)
					y += sine(q * t) > 0.f ? 0.13f : -0.13f;
				return die(t, 0.07f + 1.1f * a) * (y + 0.35f * hashNoise(n));
			}
			case 4:
				return 0.62f * die(t, 0.55f) * sine(98.f * t + 0.3f * (1.f - die(t, 0.06f))) + a * (0.5f * die(t, 0.25f) * sine(156.f * t) + 0.35f * die(t, 0.18f) * sine(209.f * t) + 0.8f * die(t, 0.05f) * dull(n)) + 0.12f * room(0.3f) * dull(n + 55);
			case 5: {
				static const float r[5] = {3079.f, 4657.f, 5981.f, 7369.f, 9241.f};
				float y = 0.f;
				for (float q : r)
					y += sine(q * t + 0.8f * sine(0.31f * q * t));
				return die(t, 1.6f) * (0.16f * (0.3f + a) * y + 0.45f * (hashNoise(n) - 0.6f * hashNoise(n - 1)));
			}
			case 6:
				return die(t, 0.35f) * 0.45f * ((sine(540.f * t) > 0.f ? 1.f : -1.f) + (0.4f + 0.8f * a) * (sine(811.f * t) > 0.f ? 0.7f : -0.7f));
			default: return bentWord(0, n, a);  // (mot5 son) after the last sound the first again: an empty place was a silent BANK
		}
	}
	/// The address the memory sees behind the wire of ADDR.
	int bentAddress(int n) const {
		auto bit = [n](int b) { return (n >> b) & 1; };
		auto put = [&](int m, int b, int v) { return v ? m | (1 << b) : m & ~(1 << b); };
		switch (stepAt(8, p[4])) {
			case 1: return put(n, 4, 1);                                 // a pin held up: half the words, twice
			case 2: return put(n, 6, 0);                                 // held down
			case 3: return put(n, 3, bit(7));                            // two pins touch
			case 4: return put(put(n, 9, bit(12)), 12, bit(9));          // two pins crossed: the blocks shuffled
			case 5: return put(put(n, 2, bit(10)), 10, bit(2));          // near and far crossed: two places at once
			case 6: return put(n, 8, bit(5));                            // fast on slow: a flutter
			case 7: return n ^ (bit(12) << kBankBits) ^ (bit(11) << (kBankBits + 1));  // out into the sounds beside
			default: return n;
		}
	}
	float bentRead(int n) const {
		const int at = bentAddress((n + (kind - BN_BD) * kBankWords) & (8 * kBankWords - 1));
		float x = 0.9f * bentWord(at >> kBankBits, at & (kBankWords - 1), kind == BN_SD ? past(3, 0.55f, 4.f) : kind == BN_TM ? past(3, 0.5f, 3.f) : p[3]);
		x = x > 1.f ? 1.f : (x < -1.f ? -1.f : x);
		int u = 32768 + static_cast<int>(32767.f * x);
		const int wire = stepAt(6, p[5]);
		if (!wire)
			return static_cast<float>(u - 32768) / 32768.f;
		auto cross = [&](int a, int b) {
			const int d = ((u >> a) ^ (u >> b)) & 1;
			u ^= (d << a) | (d << b);
		};
		switch (wire) {
			case 1: u = u & 0x7FFF ? (u & 0x7FFF) + 16384 : 32768; break;  // the sign lost: folded over
			case 2: cross(14, 13); break;
			case 3: cross(15, 9); break;
			case 4: u &= ~(1 << 12); break;
			default:
				for (int b = 0; b < 3; b++)
					cross(8 + b, 13 - b);  // six pins the wrong way round
		}
		return 0.75f * static_cast<float>(u - 32768) / 32768.f;
	}
	/// (lot 25) Where BANK starts, in words. Past the sound of a drum its second of memory is empty: the
	/// middle of the knob gave silence (-67 dB) to KICK, SNARE and TOM. There, the next drum of the memory,
	/// taken a little further in as the knob goes.
	float bentStart() const {
		static const float live[8] = {0.28f, 0.23f, 0.3f, 0.3f, 0.36f, 1.f, 0.25f, 0.28f};  // seconds that sound
		const float at = 65536.f * p[6] * p[6];
		const int b = static_cast<int>(at) >> kBankBits;
		const float in = at - static_cast<float>(b) * kBankWords, end = live[(kind - BN_BD + b) & 7] * kBankWords;
		return in <= end ? at : static_cast<float>(b + 1) * kBankWords + 0.15f * (in - end);
	}
	void startBent() {
		e[0] = 1.f;
		pos = 0;
		s[0] = 0.f;
		s[1] = bentRead(static_cast<int>(bentStart()));
	}
	void tickBent() {
		w[0] = std::exp2((p[0] - 0.5f) * (kPitch[kind].semis > 0.f ? kPitch[kind].semis : 30.f) / 6.f + pitch) * kBentRate / sr;
		w[1] = p[2] < 0.03f ? static_cast<float>(kBankWords) : expo(12000.f, 90.f, (p[2] - 0.03f) / 0.97f);
		w[2] = bentStart();
		k[0] = fall(expo(0.05f, 3.f, p[1]) * (kind == BN_HH && p[3] > 0.8f ? 1.f + 20.f * (p[3] - 0.8f) : 1.f));
		const float at = expo(900.f, 15000.f, p[7]);
		f[0].set(at, 0.54f, sr);
		f[1].set(at, 1.31f, sr);
	}
	float runBent() {
		s[0] += w[0];
		if (s[0] >= 1.f) {
			const int jump = static_cast<int>(s[0]);
			s[0] -= static_cast<float>(jump);
			pos += jump;
			if (static_cast<float>(pos) >= w[1]) {
				if (p[2] < 0.03f)
					e[0] = 0.f, s[1] = 0.f;
				else
					pos = 0;
			}
			if (e[0] > 0.f)
				s[1] = bentRead(pos + static_cast<int>(w[2]));
		}
		s[2] += 120.f * dt * (s[1] - s[2]);  // a broken word leaves a constant
		f[0].run((s[1] - s[2]) * e[0]);
		f[1].run(f[0].lp);
		e[0] *= k[0];
		return (0.25f + 0.75f * vel) * 1.3f * f[1].lp;
	}
#endif
