// FORÊT — the percussion of the world: how each instrument is built, held and heard. Read INSIDE
// monde::Voice (Monde.hpp), whose partials, contacts, crack and noise it plays with.
//   start()      a hit: the partials for the controls of now, the contacts to come
//   control()    every 16 samples: the hand (pressure), the glides, the partials' frequencies and times
//   particles()  every sample: what is thrown at random, the teeth scraped, the hand that stirs
//   feed()       every sample: a partial fed by the square of another (the steel pan, the gong)
//   after()      every sample: what the partials go through (a gourd, a membrane)
#ifdef MONDE_CORPS
	float decayBy(float shortest, float longest) const { return expo(shortest, longest, p[1]); }

	void start() {
		const float c2 = p[3], x1 = p[4], x2 = p[5], x3 = p[6], x4 = p[7], v2 = vel * vel;
		switch (kind) {
			case TABLA: {
				// Two drums, eight bols. The dayan's loaded head [Raman], its loading undone by SYAHI down to
				// the bare skin [Bessel]; what each bol keeps of it (est., after how the hand lies):
				//   NA  the rim, a finger resting on the skin: hardly any fundamental, the harmonics ring
				//   TIN inside the ring, softer: the fundamental and its octave
				//   TUN the open middle: the fundamental almost alone
				//   TE  the flat fingers that stay: nothing rings
				// The bayan [UBC]: GE open (GLIDE, MEEND), KE the flat hand; DHA = NA + GE, DHIN = TIN + GE.
				static const float bare[5] = {1.f, 1.594f, 2.136f, 2.653f, 3.156f};
				static const float shares[4][5] = {{0.16f, 0.95f, 0.75f, 0.42f, 0.24f}, {0.62f, 0.8f, 0.26f, 0.12f, 0.05f}, {1.f, 0.24f, 0.09f, 0.03f, 0.f}, {0.6f, 0.55f, 0.6f, 0.5f, 0.4f}};
				static const float times[4] = {1.15f, 1.5f, 0.95f, 0.05f};
				const int right = step3 == 6 ? 0 : step3 == 7 ? 1 : step3 < 4 ? step3 : -1;
				const bool left = step3 >= 4, slap = step3 == 5;
				const float bright = expo(0.5f, 2.f, x4);
				for (int i = 0; i < 5; i++) {
					const float loaded = (i + 1) * (1.f + 0.003f * i);
					const int s = right < 0 ? 0 : right;
					mode(A, mix(bare[i], loaded, x3), right < 0 ? 0.f : shares[s][i] * std::pow(bright, 0.5f * i) * (1.f + 0.1f * dice()),
					     (right < 0 ? times[0] : times[s]) * std::pow(i + 1.f, -0.45f));
				}
				static const float bRatio[5] = {1.f, 2.9f, 4.5f, 6.1f, 7.9f}, bShare[5] = {1.f, 0.3f, 0.16f, 0.08f, 0.04f};
				for (int i = 0; i < 5; i++)
					mode(B, bRatio[i], left ? bShare[i] * (i ? 0.3f + 1.1f * vel : 1.f) * (slap ? (i ? 1.6f : 0.55f) : 1.f) : 0.f,
					     (slap ? 0.07f : 1.1f) * std::pow(bRatio[i], -0.7f));
				if (right >= 0)
					contact(0.f, 0.85f, (right == 1 ? 0.0017f : right == 2 ? 0.0024f : right == 3 ? 0.0019f : 0.0009f) / bright);
				if (left)
					contact(right >= 0 ? 0.0012f + 0.0015f * any() : 0.f, slap ? 0.6f : 1.05f, slap ? 0.0025f : 0.0045f, B, right < 0);
				crack(right == 3 ? 0.55f : slap ? 0.75f : right == 0 ? 0.28f * bright : 0.12f * bright, right == 3 ? 1500.f : slap ? 900.f : 4600.f, 0.8f, right == 3 || slap ? 0.007f : 0.002f);
				glideA = 0.25f * v2;
				tauA = 0.02f;
				if (left && !slap) {
					// GLIDE: the palm slides in after the hit (up, to the right) or lets go (from above, to the left).
					const float g = 2.f * (x1 - 0.5f);
					riseTo = g > 0.f ? 8.f * g : 0.f;
					riseB *= g > 0.f ? 0.3f : 0.f;
					glideB = 0.5f * v2 + (g < 0.f ? -8.f * g : 0.f);
					tauB = g < 0.f ? 0.13f : 0.03f;
				}
			} break;
			case GHATAM: {
				// Fired clay, thick: the air inside (Helmholtz) when the palm claps the mouth, the belly's
				// partials (est., pairs a little apart: a pot is not quite round), the neck's above.
				const float s = c2, mouth = smooth(1.f - 2.6f * s), neck = smooth((s - 0.55f) / 0.45f), belly = 1.f - 0.8f * mouth - 0.65f * neck;
				static const float r[6] = {1.f, 1.46f, 2.08f, 2.63f, 3.31f, 4.24f};
				const float ring = expo(0.12f, 0.75f, x1);
				mode(A, 1.f, 0.12f + 1.1f * mouth, 0.42f);
				for (int i = 0; i < 6; i++) {
					const float g = belly * std::pow(0.72f, i) + neck * (i < 2 ? 0.15f : 0.62f * std::pow(0.9f, i - 2));
					mode(B, 7.6f * r[i], 0.55f * g * (1.f + 0.25f * dice()), ring * std::pow(r[i], -0.7f));
					mode(B, 7.6f * r[i] * (1.007f + 0.002f * i), 0.35f * g, 0.9f * ring * std::pow(r[i], -0.7f));
				}
				const float len = mix(mix(0.0011f, 0.0052f, mouth), 0.0005f, neck);
				contact(0.f, 1.f, len);
				contact(0.f, 1.f, len, B, false);
				crack((0.1f + 0.9f * x2) * (1.f - 0.6f * mouth), mix(3400.f, 6200.f, neck), 0.8f, 0.0016f);
				glideA = -4.f * mouth;  // the palm leaves the mouth: the air rises
				tauA = 0.03f;
			} break;
			case TAMBORIM: {
				// A six-inch nylon skin as tight as it goes, a beater of three nylon prongs that do not land
				// together. TURN: the stroke of the turned drum (virado), from below: later, softer, on the rim.
				skin(A, 9, 0.35f + 0.45f * c2, 1.f - 0.25f * c2, 0.17f, 0.6f);
				mode(FIXED, 2350.f * tuneMul(), 1.1f * x2, 0.05f);
				mode(FIXED, 3900.f * tuneMul(), 0.8f * x2, 0.035f);
				const float gap = 0.0002f + 0.0045f * x1;
				for (int i = 0; i < 3; i++)
					contact(gap * i * (1.f + 0.4f * dice()), (i ? 0.45f : 0.75f) * (1.f - 0.35f * c2), 0.0005f + 0.0008f * c2);
				crack(0.75f * (1.f - 0.4f * c2), 5200.f, 0.7f, 0.002f);
				glideA = 0.7f * v2;
				tauA = 0.015f;
			} break;
			case DUNUN: {
				// Two cow skins on a barrel (est.: their air couples them), struck by a stick that bounces or
				// stays pressed; the iron bell of the other hand. BELL past its middle: the drum fades.
				const float hold = smooth(c2), drum = sat01(2.2f - 2.2f * x1), bell = sat01(2.f * x1);
				skin(A, 9, 0.45f + 0.2f * hold, 1.05f * drum, 0.85f * expo(1.f, 0.12f, hold), 0.75f, 1.f, 1.f);
				static const float r[5] = {1.f, 1.53f, 2.61f, 3.72f, 5.17f}, s[5] = {1.f, 0.7f, 0.5f, 0.3f, 0.18f};
				const float hz = 930.f * std::exp2(2.f * (x2 - 0.5f));
				for (int i = 0; i < 5; i++) {
					mode(FIXED, hz * r[i], 0.36f * bell * s[i] * (1.f + 0.2f * dice()), 0.42f * std::pow(r[i], -0.6f));
					mode(FIXED, hz * r[i] * 1.008f, 0.2f * bell * s[i], 0.36f * std::pow(r[i], -0.6f));
				}
				contact(0.f, 1.f, mix(0.0048f, 0.0009f, x3));
				crack(drum * (0.05f + 0.75f * x3), 1700.f, 0.8f, 0.004f);
				glideA = 1.8f * v2 + 3.f * hold;
				tauA = 0.045f + 0.1f * hold;
			} break;
			case SHIME: {
				// Two thick skins roped to near the breaking point over a short bowl of wood: high, dry, a hard
				// attack. TENSION: how long and how plain it rings; FLAM: the second stick.
				skin(A, 10, 0.12f + 0.75f * c2, 1.f - 0.45f * smooth((c2 - 0.6f) / 0.4f), expo(0.09f, 0.42f, x3), mix(1.1f, 0.35f, x3), 1.f, 0.5f);
				const float wood = 2.2f * x1 * (0.35f + 0.9f * smooth((c2 - 0.4f) / 0.6f));
				mode(FIXED, 1050.f * tuneMul(), 0.7f * wood, 0.06f);
				mode(FIXED, 1890.f * tuneMul(), 0.5f * wood, 0.045f);
				mode(FIXED, 3020.f * tuneMul(), 0.35f * wood, 0.03f);
				contact(0.f, 1.f, 0.0011f);
				if (x2 > 0.03f)
					contact(expo(0.008f, 0.09f, x2) * (1.f + 0.08f * dice()), 0.7f, 0.0013f);
				crack(0.55f, 2900.f, 0.7f, 0.0035f);
				glideA = 1.3f * v2;
				tauA = 0.018f;
			} break;
			case REPIQUE: {
				// A steel shell, two nylon heads, a stick in one hand. STICK the open head; RIM stick on hoop
				// and head at once; HAND the soft low palm; SLAP the open hand's crack.
				static const float place[4] = {0.42f, 0.8f, 0.2f, 0.85f}, len[4] = {0.0011f, 0.0005f, 0.0055f, 0.0008f}, ring[4] = {0.5f, 0.42f, 0.3f, 0.2f};
				static const float metal[4] = {0.35f, 1.f, 0.05f, 0.25f}, snap[4] = {0.3f, 0.95f, 0.05f, 1.f};
				skin(A, 9, place[step3] + 0.08f * dice(), 1.f, ring[step3], 0.55f);
				mode(A, 0.5f + 0.9f * x2, 0.8f * (step3 == 2 ? 1.3f : 0.8f), 0.4f);  // the head underneath, tuned on its own (est.)
				static const float r[4] = {1180.f, 1940.f, 2870.f, 4310.f};
				for (int i = 0; i < 4; i++)
					mode(FIXED, r[i] * std::exp2(0.5f * (p[0] - 0.5f)), 0.85f * x1 * metal[step3] * std::pow(0.8f, i) * (1.f + 0.2f * dice()), 0.34f * std::pow(0.8f, i));
				contact(0.f, 1.f, len[step3]);
				crack(snap[step3], step3 == 3 ? 2400.f : 3800.f, 0.7f, step3 == 3 ? 0.006f : 0.003f);
				glideA = 1.6f * v2;
				tauA = 0.03f;
			} break;
			case TEMPLE: {
				// Camphor wood hollowed through a slit: the air inside gives the note, the walls the "tock".
				// BLOCK: the set of five, a pentatonic (est.: the usual sets), the middle one on TUNE.
				static const float semis[5] = {-5.f, -3.f, 0.f, 2.f, 4.f};
				offset += semis[step3];
				mode(A, 1.f, 0.35f + 0.85f * x1, 0.13f + 0.06f * x1);
				static const float r[5] = {1.68f, 2.41f, 3.37f, 4.62f, 6.3f}, s[5] = {0.7f, 0.6f, 0.42f, 0.3f, 0.2f};
				for (int i = 0; i < 5; i++)
					mode(A, r[i], (1.15f - 0.9f * x1) * s[i] * (1.f + 0.25f * dice()), 0.075f * std::pow(r[i], -0.5f));
				contact(0.f, 1.f, expo(0.0032f, 0.0004f, x2));
				crack(0.5f * x2, 3300.f, 1.f, 0.0015f);
				glideA = 0.4f * v2;
				tauA = 0.008f;
			} break;
			case GUIRO:
			case GUIRA: {
				// A stick drawn over a row of teeth: each is a small knock heard through two resonances [STK]
				// and the hollow of the gourd (est.). LONG one way, SHORT a flick, TWO WAY there and back.
				const bool steel = kind == GUIRA;
				const float t = tuneMul();
				if (steel) {
					const float g = 0.05f + 0.3f * x2;
					mode(FIXED, 1730.f * t, g, 0.05f);
					mode(FIXED, 2980.f * t, g, 0.06f);
					mode(FIXED, 4420.f * t, g, 0.05f);
					mode(FIXED, 6110.f * t, g, 0.04f);
				}
				else {
					mode(FIXED, 560.f * t, 0.9f * x2, 0.035f);
					mode(FIXED, 1240.f * t, 0.6f * x2, 0.025f);
				}
				f[1].set((steel ? 3200.f : 2500.f) * t, steel ? 3.5f : 6.f, sr);
				f[2].set((steel ? 8000.f : 4000.f) * t, steel ? 2.2f : 6.f, sr);
				length = decayBy(0.05f, 0.75f) * (step3 == 1 ? 0.35f : step3 == 2 ? 1.5f : 1.f) * (1.f + 0.06f * dice());
				rate = (steel ? 260.f : 130.f) * expo(0.4f, 2.5f, x1) * (0.75f + 0.4f * vel);  // teeth a second (est.)
				grainK = std::exp(-dt / (steel ? 0.0011f : 0.0022f));
				mixA = (steel ? 0.55f : 0.9f) * (1.25f - 0.35f * vel);  // pressed harder, the upper resonance comes out (est.)
				mixB = (steel ? 1.f : 0.65f) * (0.45f + 0.75f * vel);
			} break;
			case CAXIXI: {
				// A closed basket on a disc of gourd: the seeds fly, then land nearly together. ANGLE: on the
				// woven side (soft) .. on the disc (a hard knock). BACK: the way back, half as late again.
				const float t = tuneMul();
				f[1].set(3200.f * t, 4.f, sr);
				f[2].set(5600.f * t, 2.2f, sr);
				mode(FIXED, 1180.f * t, 0.8f, 0.03f);
				mode(FIXED, 2430.f * t, 0.65f, 0.022f);
				mode(FIXED, 3710.f * t, 0.4f, 0.016f);
				length = decayBy(0.012f, 0.13f) * (1.25f - 0.4f * vel) * (1.f + 0.15f * dice());
				mixA = 1.2f - 0.25f * vel;
				mixB = 0.4f + 0.75f * vel;
				grainK = std::exp(-dt / 0.0016f);
				dir = 1;
			} break;
			case CENCERRO: {
				// Two plates of steel welded into a box: its two lowest partials about a fifth apart, as the
				// 808's own cowbell copies (540 and 800 Hz); the others (est.). MOUTH the open lip (low, long),
				// the neck high and dry. WELD: how far the two plates disagree.
				static const float r[7] = {1.f, 1.49f, 2.17f, 2.83f, 3.64f, 4.71f, 6.02f};
				const float mouth = c2;
				for (int i = 0; i < 7; i++) {
					const float g = std::pow(mix(1.12f, 0.66f, mouth), i) * (i == 0 ? 0.35f + 0.85f * mouth : 0.8f) * (1.f + 0.18f * dice());
					const float t = mix(0.13f, 0.5f, mouth) * std::pow(r[i], -0.6f);
					mode(A, r[i], 0.42f * g, t);
					mode(A, r[i] * (1.f + 0.022f * x2 * (1.f + 0.3f * i)), 0.3f * g * x2, 0.85f * t);
				}
				contact(0.f, 1.f, expo(0.0016f, 0.00022f, x1));
				crack(0.15f + 0.6f * x1, 4300.f, 0.8f, 0.0015f);
			} break;
			case SAGAT: {
				// Two small thick plates of bronze, a finger each. STROKE: the edges just touch (they ring) ..
				// clapped flat and held (chick). BEAT: how far apart they were cast; CHATTER: the last touches.
				static const float r[5] = {1.f, 2.31f, 3.94f, 5.12f, 6.6f};
				const float shut = smooth(c2);
				for (int i = 0; i < 5; i++) {
					const float g = std::pow(0.72f, i) * (1.f + 0.2f * dice()), t = 3.4f * expo(1.f, 0.022f, shut) * std::pow(r[i], -0.7f);
					mode(A, r[i], 0.5f * g, t);
					mode(A, r[i] * (1.f + 0.0004f + 0.016f * x1 * x1 * (1.f + 0.2f * i)), 0.45f * g, 0.92f * t);
				}
				contact(0.f, 1.f, mix(0.00022f, 0.0006f, shut));
				for (int i = 1; i <= 3 && x2 > 0.04f; i++)
					contact((0.009f + 0.014f * any()) * i, 0.75f * x2 * std::pow(0.7f, i), 0.0002f, A, false);
				crack(0.35f + 0.7f * shut, 7200.f, 0.7f, 0.0015f + 0.006f * shut);
			} break;
			case KRAKEB: {
				// Four iron cups in two hands: they clack and hardly ring. ROLL: one clack, two, then the
				// gnawa's gallop of three; LEFT: how far the other hand's pair is from the first.
				static const float r[7] = {1.f, 1.37f, 1.92f, 2.51f, 3.28f, 4.13f, 5.4f};
				const float hz = 1480.f * std::exp2((p[0] - 0.5f) * 2.f);
				for (int i = 0; i < 7; i++) {
					const float g = 0.42f * std::pow(0.86f, i), t = expo(0.05f, 0.4f, x3) * std::pow(r[i], -0.4f);
					mode(A, hz * r[i] / 1000.f, g * (1.f + 0.25f * dice()), t);
					mode(B, hz * r[i] / 1000.f * (1.f + 0.02f * i * x3), g * (1.f + 0.25f * dice()), t);
				}
				bHz = 1000.f * std::exp2(-0.6f * x2);
				const int more = static_cast<int>(c2 * 3.99f);
				const float gap = expo(0.03f, 0.16f, x1);
				contact(0.f, 1.f, 0.00035f);
				contact(0.0025f + 0.004f * any(), 0.6f, 0.0003f, A);  // the two cups never close at once
				for (int i = 1; i <= more; i++) {
					const float at = gap * (i + (i == 1 ? 0.12f : 0.f)) + 0.004f * dice();
					contact(at, i == more ? 0.9f : 0.62f, 0.0004f, i & 1 ? B : A);
				}
				crack(0.75f, 3600.f, 0.6f, 0.004f);
			} break;
			case OPERA_GONG: {
				// The luo of the Peking opera. A hard blow stretches the bronze: the large one (its centre
				// flat) starts sharp and falls by up to three semitones, the small one (domed) starts flat and
				// rises by up to two [Fletcher]. The octave is fed by the square of the first partial [Jossic].
				static const float r[10] = {1.f, 2.f, 1.004f, 2.57f, 3.02f, 3.86f, 4.71f, 5.63f, 7.05f, 8.8f};
				const float g = 2.f * (0.5f - c2), bright = mix(0.55f, 0.92f, x2);
				for (int i = 0; i < 10; i++)
					mode(A, r[i], 0.75f * std::pow(bright, r[i] - 1.f) * (i == 1 ? 0.4f : i == 2 ? 0.55f : 1.f) * (1.f + 0.2f * dice()), 1.9f * std::pow(r[i], -0.75f));
				couple = 200.f * x1 * x1;
				contact(0.f, 1.f, 0.0026f);
				crack(0.25f + 0.5f * x2, 2600.f, 0.7f, 0.006f);
				glideA = (g > 0.f ? 3.f : 2.f) * g * mix(0.35f, 1.f, v2);
				tauA = mix(0.12f, 0.3f, c2 < 0.5f ? 1.f : 0.f);
			} break;
			case KANE: {
				// A palm-sized gong of bronze, struck inside by a tip of deer horn. CHON the middle, open; CHI
				// the inner edge, the hand closed behind; CHIKI both edges, one after the other.
				static const float r[6] = {1.f, 1.71f, 2.46f, 3.35f, 4.4f, 5.9f};
				const bool openStroke = step3 == 0;
				for (int i = 0; i < 6; i++) {
					const float edge = std::pow(mix(0.6f, 1.05f, x2), i), g = openStroke ? std::pow(mix(0.5f, 0.78f, x2), i) : (i ? 0.62f * edge : 0.28f);
					const float t = (openStroke ? 1.25f : 0.1f) * std::pow(r[i], -0.55f);
					mode(A, r[i], 0.62f * g * (1.f + 0.2f * dice()), t);
					mode(A, r[i] * 1.0035f, 0.4f * g, 0.9f * t);
				}
				const float len = expo(0.0013f, 0.00025f, x1);
				contact(0.f, 1.f, len);
				if (step3 == 2)
					contact(0.062f + 0.006f * dice(), 0.72f, 1.2f * len);
				crack(0.1f + 0.5f * x1, 5200.f, 0.9f, 0.0018f);
			} break;
			case FLEXATONE: {
				// A tongue of spring steel beaten on both faces by two wooden beads while it is shaken; the
				// thumb bends it: tighter, higher. GLIDE: the way the note comes in, from under or from above.
				static const float r[5] = {1.f, 2.76f, 5.4f, 1.003f, 8.93f}, s[5] = {0.7f, 0.36f, 0.2f, 0.4f, 0.1f};
				bars(A, r, s, 5, 0.75f, 0.55f, 0.6f);
				length = decayBy(0.12f, 2.6f);
				rate = expo(8.f, 26.f, x1);  // knocks a second (est.)
				glideA = -24.f * (c2 - 0.5f);
				tauA = 0.33f * length;
				crack(0.9f * x2, 1900.f, 1.1f, 0.0022f);
				energy = 1.f;
				phase = 1.f;
			} break;
			case GHUNGROO: {
				// Rows of small brass bells, a pellet in each: the sleigh bells' resonances [STK], three bells
				// of each a little apart. STAMP: the heel under them.
				static const float hz[5] = {2500.f, 5300.f, 6500.f, 8300.f, 9800.f}, s[5] = {1.f, 1.f, 1.f, 0.5f, 0.3f};
				const float t = tuneMul();
				for (int i = 0; i < 15; i++)
					mode(FIXED, hz[i % 5] * t * (1.f + (0.01f + 0.16f * x2) * ((i / 5 - 1) + 0.35f * dice())), 0.5f * s[i % 5] * (i % 5 ? 0.55f + 0.6f * vel : 1.15f - 0.25f * vel), 0.09f);
				bHz = 62.f;
				mode(B, 1.f, 1.3f * x1, 0.16f);
				mode(B, 2.2f, 0.7f * x1, 0.09f);
				if (x1 > 0.f)
					contact(0.f, 1.f, 0.006f, B, false);
				glideB = 5.f;
				tauB = 0.02f;
				energy = energy + 0.5f + 0.7f * vel;
				energy = energy > 1.4f ? 1.4f : energy;
				length = decayBy(0.05f, 0.7f);
				knockAll(0.35f * force());
			} break;
			case STEELPAN: {
				// A note hammered in the steel: 1 2 4 and the twelfth [Hansen], each with its twin (BEAT). The
				// octave and the double octave are not struck so much as fed, by the square of the partial an
				// octave under [Monteil]: the note opens after the hit, more when it is hit hard. AROUND: the
				// notes hammered next to it (the fourth, the fifth, the octave) that answer.
				const float w = 0.0002f + 0.008f * x3 * x3;
				const float hard = c2;
				mode(A, 1.f, 0.78f, 1.15f);
				mode(A, 2.f, 0.16f + 0.3f * hard, 0.95f);
				mode(A, 4.f, 0.05f + 0.22f * hard, 0.5f);
				mode(A, 1.f + w, 0.36f, 1.1f);
				mode(A, 2.f + 3.f * w, 0.14f + 0.14f * hard, 0.9f);
				mode(A, 3.005f, 0.04f + 0.2f * hard, 0.55f);
				mode(A, 5.03f, 0.13f * hard, 0.22f);
				mode(A, 6.12f, 0.12f * hard, 0.16f);
				static const float next[5] = {1.3348f, 1.4983f, 2.6697f, 2.9966f, 3.98f};
				for (int i = 0; i < 5; i++)
					mode(A, next[i], 0.15f * x2 * (1.f + 0.4f * dice()), 1.4f);
				couple = 260.f * x1 * x1;
				contact(0.f, 1.f, expo(0.0042f, 0.0007f, hard) * std::pow(261.6f / (baseHz > 60.f ? baseHz : 60.f), 0.35f));
				crack(0.2f * hard, 2600.f, 0.8f, 0.003f);
				glideA = 0.12f * v2;
				tauA = 0.05f;
			} break;
			case BALAFON: {
				// A bar of wood hollowed a little (est.: 1 : 2.9 : 5.6), its gourd, and the hole of the gourd
				// closed by a skin so thin that it buzzes [Gourd]: BUZZ, more when it is hit hard.
				static const float r[4] = {1.f, 2.91f, 5.63f, 9.1f};
				const float hard = c2;
				for (int i = 0; i < 4; i++)
					mode(A, r[i], 0.95f * std::pow(mix(0.3f, 0.62f, hard), i) * (1.f + 0.15f * dice()), 0.42f * std::pow(r[i], -0.75f));
				mode(A, 0.993f, 0.75f * x2, 0.16f);
				mode(FIXED, 340.f, 0.16f, 0.03f);
				contact(0.f, 1.f, expo(0.0034f, 0.0006f, hard));
				crack(0.08f + 0.25f * hard, 2300.f, 0.8f, 0.003f);
				buzz = 1.5f * x1;
				f[1].set(1500.f, 0.8f, sr);
				f[2].set(5200.f, 0.7f, sr);
			} break;
			case ANGKLUNG: {
				// Two or three tubes of bamboo an octave apart, shaken: each slides in its groove and knocks at
				// both ends, so the note is a tremolo of knocks. TUBES: the low one .. the high ones.
				static const float r[6] = {1.f, 1.004f, 2.f, 2.007f, 4.01f, 2.83f};
				const float lowT = mix(1.1f, 0.25f, x1), highT = mix(0.1f, 0.95f, x1);
				const float s[6] = {0.6f * lowT, 0.4f * lowT, 0.6f * highT, 0.4f * highT, 0.42f * highT, 0.12f};
				for (int i = 0; i < 6; i++)
					mode(A, r[i], s[i], 0.32f * std::pow(r[i], -0.5f));
				length = decayBy(0.1f, 2.2f);
				rate = expo(7.f, 22.f, c2);  // knocks a second (est.)
				crack(1.1f * x2, 2800.f, 1.6f, 0.0045f);
				energy = 1.f;
				phase = 1.f;
			} break;
			case BERIMBAU: {
				// A bow, a steel wire struck by a stick, a coin or a stone near its foot, a gourd that the
				// player opens and shuts on the belly [Vilao]. DONG the open wire; TCHI the coin held against
				// it, loose: it buzzes and dies; DIN the coin pressed: a tone higher (est.).
				const bool tchi = step3 == 1;
				offset += step3 == 2 ? 2.f : tchi ? 1.f : 0.f;
				const float at = 0.06f + 0.4f * x4 + 0.02f * dice(), t = tchi ? 0.16f : step3 == 2 ? 1.f : 1.5f;
				wire(15, at, t, 0.00025f, 0.55f);
				contact(0.f, 0.95f, 0.0009f);
				crack(0.4f, 3000.f, 0.8f, 0.0022f);
				buzz = (tchi ? 2.6f : 0.5f) * x1 * (0.4f + 0.6f * vel);
				rough = x3 * x3 * (0.35f + 0.65f * vel);  // the caxixi in the hand that holds the stick
				f[2].set(4200.f, 2.f, sr);
				f[3].set(tchi ? 1800.f : 2600.f, 0.8f, sr);
				grainK = std::exp(-dt / 0.0016f);
				glideA = 0.25f * v2;
				tauA = 0.05f;
			} break;
			case GOPICHAND: {
				// One wire from a skin to the top of a split bamboo: squeezed, the bamboo slackens it and the
				// note falls, let go it climbs back: here SQUEEZE raises, as the hand hears it. GLIDE: how the
				// note comes in, from an octave under or over; WOBBLE: the hand that pumps.
				wire(14, 0.05f + 0.42f * x1 + 0.015f * dice(), 1.1f, 0.0001f, 0.5f);
				mode(FIXED, 214.f, 0.5f * x2, 0.09f);
				mode(FIXED, 402.f, 0.35f * x2, 0.07f);
				contact(0.f, 1.f, 0.0007f);
				crack(0.2f, 2400.f, 0.8f, 0.002f);
				f[1].set(430.f, 2.4f, sr);
				glideA = 24.f * (c2 - 0.5f);
				tauA = 0.09f * decayBy(0.5f, 2.f);
				lfo = 0.f;
			} break;
			case RAINSTICK: {
				// A dried cactus, its thorns driven inside, small stones that fall from one to the next: grains
				// at random among fourteen short rings (est.), a curve over the time it takes to empty.
				const float t = tuneMul() * expo(1.5f, 0.65f, x1) * (0.85f + 0.25f * vel);
				for (int i = 0; i < 14; i++) {
					const float hz = 2600.f * t * std::exp2((0.3f + 2.4f * x2) * ((i + 0.5f) / 14.f - 0.5f) + 0.05f * dice());
					mode(FIXED, hz, 0.5f * std::pow(hz / 2600.f, 0.8f * (vel - 0.7f)), 0.014f + 0.02f * x1);
				}
				length = decayBy(0.8f, 11.f);
				rate = expo(45.f, 1500.f, c2) * (0.6f + 0.6f * vel);
			} break;
			case BRUSHES: {
				// Wires drawn over a rough-coated head. The noise is as loud and as bright as the hand is fast:
				// HALF an arc, CIRCLE the whole turn (two arcs, the second lighter), TAP DRAG a tap that slides
				// off, FAN the wires opened and thrown outward.
				const float t = tuneMul();
				length = decayBy(0.09f, 1.3f) * (step3 == 1 ? 1.35f : step3 == 3 ? 0.55f : 1.f) * (1.f + 0.05f * dice());
				skin(FIXED, 6, 0.4f, 0.22f * x3, 0.16f, 0.7f, 178.f * t);
				if (step3 == 2 || step3 == 3)
					contact(0.f, step3 == 2 ? 1.f : 0.5f, 0.005f);
				crack(step3 == 2 ? 1.1f : 0.25f, 2600.f * t, 0.6f, 0.012f);
				if (step3 != 2 && step3 != 3)
					crackAmp = 0.f;
				mixA = 1.15f - 0.25f * vel;
				mixB = 0.4f + 0.8f * vel;
				f[2].set(7200.f * t, 0.7f, sr);
				f[3].set(4600.f * t, 1.1f, sr);
			} break;
			default: break;
		}
		if (kind == BERIMBAU && rough > 0.01f)
			energy = 1.f;
	}
	/// A struck wire: `count` partials, struck at `at` of its length, a little stiff.
	void wire(int count, float at, float seconds, float stiff, float tilt) {
		float sum = 0.f;
		const int from = n;
		for (int h = 1; h <= count; h++) {
			const float s = sine(0.5f * h * at) * std::pow(static_cast<float>(h), -tilt);
			mode(A, h * std::sqrt(1.f + stiff * h * h), s, seconds / (1.f + 0.13f * (h - 1)));
			sum += s * s;
		}
		sum = 1.f / std::sqrt(sum + 1e-9f);
		for (int i = from; i < n; i++)
			amp[i] *= sum;
	}
	void knockAll(float e) {
		for (int i = 0; i < n; i++)
			if (grp[i] == FIXED)
				knock(i, e * rnd.next());
	}

	/// What CTRL 1 does to a voice.
	bool damps() const { return kind == TAMBORIM || kind == DUNUN || kind == SHIME || kind == REPIQUE || kind == TEMPLE || kind == CENCERRO || kind == SAGAT || kind == KRAKEB || kind == OPERA_GONG || kind == KANE || kind == STEELPAN || kind == BALAFON; }

	void control() {
		const float h = kTick * dt, c1 = p[2];
		glideA *= std::exp(-h / tauA);
		glideB *= std::exp(-h / tauB);
		riseB += (riseTo - riseB) * (1.f - std::exp(-h / 0.09f));
		// The hand: a knob's share lasts as the stroke does, the pressure as long as the pad is down.
		const float down = c1 < press ? c1 : press;
		hand *= std::exp(-h / 0.35f);
		const float hold = down + (c1 - down) * hand;
		bendTo = 0.f;
		float damp = 0.f, shape = 0.f;
		switch (kind) {
			case TABLA: bendTo = 12.f * c1; break;                      // the bayan alone
			case GHATAM: bendTo = -5.f * c1; damp = 0.35f * c1; break;  // the mouth closed by the belly: lower, drier
			case TAMBORIM: bendTo = 4.f * c1; damp = c1; break;
			case FLEXATONE: bendTo = 12.f * c1; break;
			case GOPICHAND: bendTo = 12.f * c1; break;
			default:
				if (damps())
					damp = c1;
		}
		bend += (bendTo - bend) * (1.f - std::exp(-h / 0.025f));
		if (kind == GOPICHAND && p[6] > 0.f) {
			lfo += h * expo(1.5f, 11.f, p[7]);
			lfo -= std::floor(lfo);
			shape = -7.f * p[6] * (0.5f - 0.5f * sine(lfo + 0.25f));
		}
		scrapeAndShake(h, hold);
		if (kind == BERIMBAU) {
			// WAH: the gourd starts on the belly and leaves it.
			const float shut = 1.f - (1.f - c1) * (1.f - p[5] * std::exp(-clock / 0.11f));
			open += (1.f - shut - open) * (1.f - std::exp(-h / 0.012f));
			f[1].set(expo(210.f, 640.f, open), 2.6f, sr);  // (est.)
		}
		// The partials: only when something moved.
		const float a = baseHz * fexp2((keyed ? 0.f : kPitch[kind].law == 1 ? (p[0] - 0.5f) * kPitch[kind].semis / 6.f : 0.f) + pitch
		                               + (offset + glideA + shape + (kind == TABLA ? 0.f : bend)) / 12.f);
		float b = bHz;
		if (kind == TABLA)
			b = 92.f * fexp2((p[0] - 0.5f) + 2.f * (p[5] - 0.5f) + pitch + (offset + glideB + riseB + bend) / 12.f);
		else if (kind == GHATAM)
			b = baseHz * fexp2((p[0] - 0.5f) * 2.f + pitch + offset / 12.f);  // the clay: neither the palm nor the belly moves it
		else if (kind == KRAKEB)
			b = bHz * fexp2(pitch);
		else
			b = bHz * fexp2(glideB / 12.f);
		const float stretch = kind == GUIRO || kind == GUIRA || kind == CAXIXI || kind == GHUNGROO || kind == RAINSTICK || kind == BRUSHES || kind == FLEXATONE || kind == ANGKLUNG
		                          ? 1.f : expo(0.3f, 3.f, p[1]);
		const float times = stretch * expo(1.f, 0.035f, damp);
		if (std::fabs(a - lastA) > 2e-6f * a || std::fabs(b - lastB) > 2e-6f * b || times != lastT) {
			lastA = a;
			lastB = b;
			lastT = times;
			const float now = fexp2(pitch - hitPitch);
			for (int i = 0; i < n; i++) {
				const float hz = (grp[i] == A ? a : grp[i] == B ? b : now) * ratio[i], w = hz * dt;
				if (w > 0.45f || w <= 0.f) {
					co[i] = si[i] = 0.f;
					continue;
				}
				float t = t60[i] * times * (damp > 0.f ? 1.f / (1.f + 0.8f * damp * i) : 1.f);
				t = t < 0.002f ? 0.002f : t;
				const float r = std::exp(-6.9077553f * dt / t);
				co[i] = r * sine(w + 0.25f);
				si[i] = r * sine(w);
			}
		}
		// Rest.
		if (pending <= 0 && pulse[0].pos >= pulse[0].len && pulse[1].pos >= pulse[1].len && nEnv < 1e-5f && grain < 1e-5f && level < 1e-5f && energy < 1e-4f && quiet < 1e-5f) {
			active = false;
			for (int i = 0; i < kModes; i++)
				re[i] = im[i] = 0.f;
			for (Filt& x : f)
				x.clear();
		}
	}
	float hitPitch = 0.f;  // the fixed partials hold the pitch voltage of the hit already (tuneMul())

	/// What goes on after the hit: a length that passes, a hand that keeps shaking or scraping.
	void scrapeAndShake(float h, float hold) {
		switch (kind) {
			case GUIRO:
			case GUIRA: {
				// The stick's speed over the stroke: it starts slow and ends fast (ACCEL), two ways apart.
				const float u = clock / length;
				float v = 0.f;
				if (u < 1.f) {
					float w = step3 == 2 ? (u < 0.62f ? u / 0.62f : (u - 0.62f) / 0.38f) : u;
					v = smooth(w * 12.f) * smooth((1.f - w) * 10.f) * mix(1.3f, 0.45f + 1.2f * w, p[6]);
					if (step3 == 2 && u >= 0.62f)
						v *= 1.35f;
				}
				else if (hold > 0.02f) {  // back and forth while the pad is down
					phase += h * 3.6f;
					v = std::fabs(sine(phase)) * hold * 1.2f;
				}
				level = 0.f;
				energy = v > 1e-3f || hold > 0.02f ? v : 0.f;
				chance = rate * v * dt;
			} break;
			case CAXIXI: {
				// The flight, then the landing: a bell of collisions 2 to 25 ms wide.
				const float late = 0.004f + 0.35f * length, wide = 0.25f * length, seeds = expo(9.f, 90.f, p[4]);
				auto fall = [&](float t) { t = (t - late) / wide; return t * t < 12.f ? std::exp(-0.5f * t * t) : 0.f; };
				float c = fall(clock);
				if (p[5] > 0.02f)
					c += 0.6f * p[5] * fall(clock - (0.055f + 1.2f * length));
				if (hold > 0.02f) {
					phase += h * 7.5f;
					phase -= std::floor(phase);
					c += hold * std::exp(-40.f * (phase - 0.5f) * (phase - 0.5f));
				}
				chance = c * seeds / (2.5f * wide) * dt;
				energy = clock < late + 4.f * wide + (p[5] > 0.02f ? 0.055f + 1.2f * length : 0.f) || hold > 0.02f ? 1.f : 0.f;
			} break;
			case FLEXATONE:
			case ANGKLUNG: {
				const float u = clock / length;
				float e = u < 1.f ? smooth((1.f - u) * 3.f) * (1.f - 0.45f * u) : 0.f;
				if (kind == ANGKLUNG && hold > e)
					e = hold;
				energy = e > 0.02f ? e : 0.f;
			} break;
			case GHUNGROO: {
				energy *= std::exp(-h / length);
				energy += 7.f * hold * h * (1.f - (energy < 1.f ? energy : 1.f));
				if (energy < 1e-3f)
					energy = 0.f;
				chance = expo(60.f, 900.f, p[3]) * (energy < 1.f ? energy : 1.f) * dt;
			} break;
			case RAINSTICK: {
				// TILT: the pad down holds the tube at the height of its fall.
				const float u = clock / length;
				if (u > 0.4f && press > 0.02f)
					clock -= h * sat01(4.f * press);
				const float e = u < 1.f ? smooth(u * 9.f) * std::pow(1.f - u, 1.3f) : 0.f;
				energy = e > 1e-3f ? e * (1.f + 0.8f * p[2]) : 0.f;
				chance = rate * energy * dt;
			} break;
			case BERIMBAU: {
				// The seeds of the caxixi land just after the stick.
				const float t = (clock - 0.012f) / 0.007f;
				chance = rough > 0.01f && t * t < 14.f ? 2600.f * std::exp(-0.5f * t * t) * dt : 0.f;
				energy = clock < 0.05f && rough > 0.01f ? 1.f : 0.f;
			} break;
			case BRUSHES: {
				const float u = clock / length, one = step3 == 1 ? 0.56f : 1.f;
				float v = 0.f;
				if (u < 1.f) {
					const float w = u < one ? u / one : (u - one) / (1.f - one);
					v = step3 == 3 ? smooth(w * 7.f) * std::pow(1.f - w, 1.6f) * 1.5f
					  : step3 == 2 ? smooth(w * 14.f) * (1.f - w) * 0.8f
					               : std::pow(sine(0.5f * w), 0.8f) * (0.75f + 0.5f * w) * (u < one ? 1.f : 0.7f);
				}
				if (press > 0.02f && u > 0.5f) {  // the stir that goes on under the finger
					phase += h * 1.6f;
					const float s = press * (0.45f + 0.4f * sine(phase));
					v = v > s ? v : s;
				}
				const float push = 0.45f + 0.75f * p[2];
				levelTo = v * push * force();
				levelK = 1.f - std::exp(-dt / 0.004f);
				energy = levelTo > 1e-4f ? 1.f : 0.f;
				const float t = tuneMul();
				f[1].set(t * mix(1500.f, 3900.f, sat01(v)) * mix(1.25f, 0.8f, p[2]), 0.75f, sr);  // faster = brighter, pressed = darker
			} break;
			default: break;
		}
	}

	void particles() {
		switch (kind) {
			case GUIRO:
			case GUIRA:
				if (chance > 0.f) {
					lfo += chance * (1.f + 0.25f * dice());
					if (lfo >= 1.f) {  // a tooth
						lfo -= std::floor(lfo);
						const float e = force() * (0.45f + 0.55f * energy) * (0.65f + 0.35f * any());
						grain = e > grain ? e : grain;
						for (int i = 0; i < n; i++)
							in[i] += 0.55f * e * amp[i];
					}
				}
				break;
			case CAXIXI:
				if (chance > 0.f && any() < chance) {
					const float e = force() * (0.35f + 0.65f * any()) * 0.5f, hard = p[3];
					grain += e * (1.f - 0.75f * hard);
					for (int i = 0; i < n; i++)
						in[i] += 0.7f * e * hard * amp[i] * (0.6f + 0.4f * rnd.next());
				}
				break;
			case BERIMBAU:
				if (chance > 0.f && any() < chance)
					grain += 0.22f * rough * (0.4f + 0.6f * any());
				break;
			case GHUNGROO:
				if (chance > 0.f && any() < chance) {
					const int i = static_cast<int>(any() * 14.999f);
					in[i] += amp[i] * force() * (0.3f + 0.7f * any()) * (rnd.next() > 0.f ? 0.8f : -0.8f);
				}
				break;
			case RAINSTICK:
				if (chance > 0.f && any() < chance) {
					const int i = static_cast<int>(any() * 13.999f);
					const float e = any();
					in[i] += amp[i] * force() * (0.15f + 0.85f * e * e) * (rnd.next() > 0.f ? 1.f : -1.f);
				}
				break;
			case FLEXATONE:
			case ANGKLUNG:
				if (energy > 0.f) {
					phase += rate * (0.7f + 0.3f * energy) * dt;
					if (phase >= 1.f) {
						phase = 0.18f * dice();
						dir = -dir;
						contact(0.f, energy * (dir > 0 ? 0.85f : 0.65f), kind == FLEXATONE ? 0.0004f : 0.0012f);
					}
				}
				break;
			case BRUSHES: {
				level += (levelTo - level) * levelK;
				const float rub = 0.12f * level * rnd.next();  // the head answers the wires
				for (int i = 0; i < n; i++)
					in[i] += rub * amp[i];
			} break;
			default: break;
		}
	}

	/// The quadratic coupling 1:2 (and 2:4 on the pan): a sine squared is a sine an octave up.
	void feed() {
		const float k = couple * dt;
		in[1] += k * re[0] * im[0];
		if (kind == STEELPAN)
			in[2] += 0.7f * k * re[1] * im[1];
		else
			in[4] += 0.6f * k * re[1] * im[0];  // the gong spreads higher (est.)
	}

	float after(float y) {
		switch (kind) {
			case GUIRO:
			case GUIRA:
			case CAXIXI: {
				if (grain <= 1e-6f && quiet < 1e-5f)
					return y;
				const float x = white() * grain;
				grain *= grainK;
				f[1].run(x);
				f[2].run(x);
				return y + 2.2f * (mixA * f[1].k * f[1].bp + mixB * f[2].k * f[2].bp);
			}
			case BALAFON: {
				// The membrane slaps one way only: noise and harmonics when the bar swings that way.
				const float o = y > 0.f ? y : 0.f;
				f[1].run(o * o * buzz * (1.1f + 0.7f * rnd.next()));
				f[2].run(f[1].hp);
				return y + 1.3f * f[2].lp;
			}
			case BERIMBAU: {
				const float o = y > 0.f ? y : 0.f;
				f[3].run(o * buzz * (0.6f + 0.6f * rnd.next()));
				float s = y + 0.9f * f[3].hp;
				f[1].run(s);
				s = s * (0.22f + 0.3f * open) + (0.7f + 0.55f * open) * f[1].bp * 0.62f;
				if (grain > 1e-6f) {
					f[2].run(white() * grain);
					grain *= grainK;
				}
				else
					f[2].run(0.f);
				return s + 1.8f * f[2].k * f[2].bp;
			}
			case GOPICHAND:
				f[1].run(y);
				return tanhF(0.62f * y + (0.25f + 0.75f * p[5]) * f[1].bp * 0.5f);
			case BRUSHES: {
				if (level < 1e-6f && quiet < 1e-5f)
					return y;
				// COAT: the grain of the head, a noise whose level crackles.
				follow += 0.18f * (48000.f * dt) * (0.5f + 0.5f * white() - follow);
				const float w = white() * level * mix(1.f, 0.35f + 5.f * follow * follow, p[4]);
				f[1].run(w);
				f[2].run(w);
				f[3].run(3.f * white() * level * level * p[5]);
				return y + 1.1f * mixA * f[1].k * f[1].bp + 0.45f * mixB * f[2].hp + 1.1f * f[3].hp;
			}
			default: return y;
		}
	}
#endif
