// FORÊT — the second PERCUSSION block (reanalysis 3, 2026-11-19), the sound.
// No include guard and no namespace: this file is read INSIDE perc::Voice
// (Perc.hpp), whose partials, strike, burst, sizzle and noise it plays with.
// The names and the tables are in Perc2Defs.hpp.
//
//   DHOLAK    the Indian barrel drum: the bass side (a goatskin loaded inside,
//             the palm presses it: BEND, the pressure, up to a fifth) and the
//             treble side (a thin head whose partials are nearly harmonic, as
//             the tabla's [Raman]); SIDE 0 the bass alone .. 1 the treble.
//   DAF       the large Persian frame drum, with the iron rings sewn inside
//             (they rattle after the stroke): STROKE 0 the dum (the middle,
//             deep) .. 1 the bak (the edge, a crack).
//   TAR       the same frame without rings, a thinner head: dum .. tek.
//   VIBRASLAP the jawbone's modern copy: the ball knocks a wooden box whose
//             loose metal teeth rattle, faster at first then slower as it
//             dies; RATE the speed of the rattle, the pressure the hand that
//             stops it.
//   WHISTLE   the samba whistle (apito): a pea inside a chamber, which makes
//             the tone trill; DECAY how long it is blown, TRILL (the
//             pressure) how hard the pea rattles, BREATH the air around it.
//   HARDTAIL  the hardstyle kick: a clean punch (a sine falling from PUNCH's
//             height), then the TAIL, a sine in Core's key (NOTE: its degree,
//             folded between 41 and 82 Hz) driven hard (DRIVE, the pressure)
//             and falling a little: the drive on the tail alone, the punch
//             kept clean (MANQUES §2.11: "la distorsion de la queue seule, la
//             hauteur de la queue sur la gamme"). DECAY = the tail's length.
//   SCRATCH   a turntable: the record holds a buzzing vowel (a sawtooth
//             through two formants); the hand moves it (MOTION: 0 baby,
//             0.25 chirp, 0.5 stab, 0.75 tear, 1 flare), so its pitch and its
//             formants follow the speed of the hand and change sign with it;
//             FADER (the pressure) chops it as a transformer does. DECAY = the
//             length of the gesture. Hip-hop, trap, breaks, drum & bass.
//
// Figures marked (est.) are judgement. [Raman] C. V. Raman, The Indian
// musical drums (1934): the loaded head's nearly harmonic partials.
// Nothing allocated, nothing locked: the voice's own arrays and filters.

	// --- the state of the voices of this block -----------------------------------------
	float x2T = 0.f, x2Len = 0.f, x2Rate = 0.f, x2Click = 0.f, x2ClickK = 0.85f, x2Env0 = 1.f;
	float x2Bright = 0.f, x2Breath = 0.f, x2Shape = 0.f, x2Fader = 1.f, x2Punch = 4.f;
	float x2G1 = 0.f, x2G2 = 0.f;
	int x2Count = 0;
	lib::Svf x2f1, x2f2;
	static constexpr float kScratchGain = 1.9f, kScratchSat = 2.f;  // (fusion 6) SCRATCH's level, see osc2

	static bool block2(int k) { return k >= DHOLAK && k <= SCRATCH; }  // (v2 moteurs) the third block after it (Perc3.hpp)
	static bool osc2Kind(int k) { return k == VIBRASLAP || k == WHISTLE || k == HARDTAIL || k == SCRATCH; }

	/// The setup of a voice of this block. True: an oscillator voice, whose
	/// setup is complete (no partials); false: partials in [0, m), as the others.
	bool setup2(const lib::Controls& c, float sr, int& m, float t12, float v2) {
		float c2 = c.c2;
		auto free12 = [&](float hz) { return hz * t12; };
		x2T = 0.f;
		x2Count = 0;
		switch (kind) {
			case DHOLAK: {
				float s = c2;
				baseHz = free12(110.f);
				m = object(plonk::DRUMHEAD, 8, 0.85f, 0, 1.1f * (1.f - s));
				times(0, m, 0.6f, 0.8f);
				split = m;
				// The treble head: fixed partials (the palm bends the bass side only).
				static const float r[5] = {1.f, 2.f, 3.01f, 4.03f, 5.05f};
				float th = 330.f * t12;
				for (int i = 0; i < 5; i++)
					m = partial(m, th * r[i], (0.3f + 0.7f * s) * (i == 0 ? 0.55f : 0.6f / std::sqrt(static_cast<float>(i + 1))), 0.45f * std::pow(r[i], -0.5f), true);
				mallet(lib::lerp(0.005f, 0.0009f, s) * (1.4f - 0.7f * vel), sr);
				glide = 2.f * v2 * (1.f - s);
				glideTau = 0.07f;
				bendRange = 7.f;
				burst(0.4f * s * vel, 3800.f, 0.8f, 0.002f, sr);
				return false;
			}
			case DAF: {
				float s = c2;
				baseHz = free12(82.f);
				m = object(plonk::DRUMHEAD, 10, lib::lerp(0.95f, 0.12f, s), 0);
				times(0, m, 0.8f * (1.f - 0.4f * s), 0.7f);
				split = m;
				// The rings (est.: eight iron rings, 2.3 to 7.2 kHz), struck by the stroke and again.
				static const float ring[8] = {2300.f, 2870.f, 3520.f, 4110.f, 4790.f, 5530.f, 6260.f, 7180.f};
				float jg = (0.3f + 0.4f * s) * std::sqrt(vel) * 0.25f;
				for (int i = 0; i < 8; i++)
					m = partial(m, ring[i] * (1.f + 0.05f * (random01() - 0.5f)), jg, 0.5f, true, jg);
				mallet(lib::lerp(0.006f, 0.0009f, s) * (1.4f - 0.7f * vel), sr);
				rehitBloom = true;
				rehits(4, 0.007f, 0.011f, 0.5f * vel, 0.6f, sr, 0.0008f);
				setSizzle(0.1f * (0.4f + 0.6f * s) * vel, 4000.f, 6500.f, 0.003f, 0.45f, sr);
				burst(0.5f * smooth((s - 0.6f) / 0.4f) * vel, 2600.f, 0.8f, 0.004f, sr);
				glide = 0.8f * v2;
				glideTau = 0.05f;
				return false;
			}
			case TAR: {
				float s = c2;
				baseHz = free12(120.f);
				m = object(plonk::DRUMHEAD, 12, lib::lerp(0.9f, 0.1f, s), 0);
				times(0, m, 0.65f, 0.55f);
				split = m;
				mallet(lib::lerp(0.005f, 0.0008f, s) * (1.4f - 0.7f * vel), sr);
				burst(0.35f * smooth((s - 0.4f) / 0.6f) * vel, 3200.f, 0.9f, 0.002f, sr);
				glide = 0.6f * v2;
				glideTau = 0.04f;
				return false;
			}
			case VIBRASLAP: {
				baseHz = t12;
				oEnv = x2Env0 = 0.25f + 0.75f * vel;
				oK = std::exp(-1.f / (lib::expo(0.12f, 0.9f, c.decay) * sr));
				x2Rate = lib::expo(18.f, 45.f, c2);
				x2Click = 0.f;
				x2ClickK = std::pow(0.85f, 48000.f / sr);  // (an2212 moteurs) the knock as long at every rate (96 kHz: 8 dB under)
				ph[0] = 0.999f;  // the first rattle at once
				x2Bright = vel;
				x2G1 = svfG(820.f * t12, sr);   // the box (est.)
				x2G2 = svfG(3300.f * t12, sr);  // the teeth (est.)
				burst(0.5f * vel, 2500.f, 0.9f, 0.002f, sr);
				break;
			}
			case WHISTLE: {
				baseHz = free12(2700.f);
				oEnv = 0.25f + 0.75f * vel;
				x2Len = lib::expo(0.06f, 0.9f, c.decay);
				x2Breath = c2;
				x2Bright = vel;
				x2G1 = svfG(baseHz, sr);
				ph[0] = ph[1] = 0.f;
				break;
			}
			case HARDTAIL: {
				float hz = acoustic::noteHz(acoustic::keyNoteTuned(key, 36, c.tune));
				while (hz > 82.5f)
					hz *= 0.5f;
				while (hz < 41.f)
					hz *= 2.f;
				baseHz = hz;
				oEnv = 0.25f + 0.75f * vel;
				x2Len = lib::expo(0.12f, 0.9f, c.decay);
				x2Punch = lib::expo(3.f, 12.f, c2);  // the punch starts this many times higher
				x2Bright = vel;
				x2G1 = svfG(5000.f, sr);
				ph[0] = 0.f;
				burst(0.5f * vel, 4500.f, 0.8f, 0.0015f, sr);
				break;
			}
			case SCRATCH: {
				baseHz = free12(150.f);
				oEnv = 0.3f + 0.7f * vel;
				x2Len = lib::expo(0.08f, 0.6f, c.decay);
				x2Shape = c2;
				x2Bright = vel;
				x2Fader = 1.f;
				ph[0] = ph[2] = 0.f;
				break;
			}
			default: return false;
		}
		x2f1.clear();
		x2f2.clear();
		return true;
	}

	/// One sample of an oscillator voice of this block.
	float osc2(const lib::Controls& c, float sr) {
		float pitchR = std::exp2(c.pitch);
		float c1 = clamp01(c.c1);
		float t = x2T;
		x2T += 1.f / sr;
		switch (kind) {
			case VIBRASLAP: {
				// The rattle slows as it dies (est.: to 60 % of its first rate).
				ph[0] += x2Rate * (0.6f + 0.4f * oEnv / x2Env0) / sr;
				if (ph[0] >= 1.f) {
					ph[0] -= 1.f;
					x2Click = std::sqrt(sr / 48000.f);  // (an2212 moteurs) the noise's density: as loud at every rate
				}
				float e = x2Click * noise.next();
				x2Click *= x2ClickK;
				x2f1.step(e, x2G1, 0.12f);
				x2f2.step(e, x2G2, 0.06f);
				float y = oEnv * (0.6f * x2f1.band + (0.4f + 0.6f * x2Bright) * x2f2.band);
				oEnv *= oK;
				if (c1 > 0.f)
					oEnv *= 1.f - 0.002f * c1 * (48000.f / sr);  // the hand: about 10 ms (an2212 moteurs: at every rate)
				if (oEnv < 1e-6f)
					oEnv = 0.f;
				return y;
			}
			case WHISTLE: {
				if (t > x2Len + 0.2f) {
					oEnv = 0.f;
					return 0.f;
				}
				float a = std::min(1.f, t / 0.012f);
				float rel = t > x2Len ? std::exp(-(t - x2Len) / 0.025f) : 1.f;
				float trill = 0.2f + 0.8f * c1;
				ph[1] += (38.f + 10.f * c1) / sr;
				if (ph[1] >= 1.f)
					ph[1] -= 1.f;
				float lfo = lib::fastSin(ph[1]);
				float fall = t > x2Len ? std::exp2(-std::min(1.f, (t - x2Len) / 0.05f) / 12.f) : 1.f;  // the breath lets go: a semitone down
				float hz = baseHz * pitchR * (1.f + 0.025f * trill * lfo) * fall;
				ph[0] += hz / sr;
				if (ph[0] >= 1.f)
					ph[0] -= 1.f;
				float d = 1.f + 2.f * x2Bright;
				float tone = lib::fastTanh(d * lib::fastSin(ph[0])) / lib::fastTanh(d);  // a harder blow, more harmonics
				float am = 1.f - 0.5f * trill * (0.5f + 0.5f * lfo);
				x2f1.step(noise.next(), x2G1, 0.5f);
				return oEnv * a * rel * am * (tone + 0.6f * x2Breath * x2f1.band);
			}
			case HARDTAIL: {
				if (t > x2Len + 0.3f) {
					oEnv = 0.f;
					return 0.f;
				}
				float sweep = std::exp(-t / 0.010f);
				float hz = baseHz * pitchR * (1.f + (x2Punch - 1.f) * sweep) * std::exp2(-2.f * std::min(1.f, t / x2Len) / 12.f);  // (est.) the tail falls two semitones
				ph[0] += hz / sr;
				if (ph[0] >= 1.f)
					ph[0] -= 1.f;
				float s = lib::fastSin(ph[0]);
				float w = smooth((t - 0.02f) / 0.04f);  // 20 .. 60 ms: the drive comes in on the tail
				float drive = 1.f + 14.f * c1 * (0.7f + 0.3f * x2Bright);
				float d = lib::fastTanh(drive * s) / lib::fastTanh(drive);
				x2f1.step(s * (1.f - w) + 0.8f * d * w, x2G1, 1.f);
				float amp = t < x2Len ? 1.f : std::exp(-(t - x2Len) / 0.03f);
				return oEnv * amp * x2f1.low;
			}
			case SCRATCH: {
				float u = t / x2Len;
				if (u >= 1.f) {
					oEnv = 0.f;
					return 0.f;
				}
				const float tau = 2.f * lib::kPi;
				int motion = static_cast<int>(clamp01(x2Shape) * 4.99f);
				float v = 0.f, g = 1.f;
				switch (motion) {
					case 0: v = 2.2f * std::sin(tau * u); break;  // BABY: forward, back
					case 1:  // CHIRP: the fader shut on the turns
						v = 2.2f * std::sin(tau * u);
						g = smooth((std::fabs(std::sin(tau * u)) - 0.3f) / 0.4f);
						break;
					case 2:  // STAB: forward, the fader shut for the way back
						v = 3.f * std::max(0.f, std::sin(tau * u));
						g = 1.f - smooth((u - 0.45f) / 0.1f);
						break;
					case 3:  // TEAR: forward, back in two pulls
						v = u < 0.4f ? 2.2f * std::sin(lib::kPi * u / 0.4f)
						  : u < 0.7f ? -2.f * std::sin(lib::kPi * (u - 0.4f) / 0.3f) : -2.f * std::sin(lib::kPi * (u - 0.7f) / 0.3f);
						break;
					default: {  // FLARE: the baby's motion, the fader clicked shut twice a way
						v = 2.2f * std::sin(tau * u);
						static const float at[4] = {0.18f, 0.32f, 0.68f, 0.82f};
						for (float a : at)
							g = std::min(g, smooth(std::fabs(u - a - 0.03f) / 0.03f));
					} break;
				}
				// FADER: the transformer's cut, 24 a second (est.), softened by 1 ms.
				ph[2] += 24.f / sr;
				if (ph[2] >= 1.f)
					ph[2] -= 1.f;
				x2Fader += ((ph[2] < 0.5f ? 1.f : 0.f) - x2Fader) * (1.f - std::exp(-1.f / (0.001f * sr)));
				g *= 1.f - c1 * (1.f - x2Fader);
				// The record: its sawtooth read at the hand's speed (backwards: reversed).
				ph[0] += baseHz * pitchR * v / sr;
				ph[0] -= std::floor(ph[0]);
				float saw = 2.f * ph[0] - 1.f;
				float av = std::fabs(v);
				if (--x2Count <= 0) {
					x2Count = 16;
					x2G1 = svfG(std::max(60.f, 730.f * av * pitchR), sr);   // the formants move with the speed
					x2G2 = svfG(std::max(90.f, 1250.f * av * pitchR), sr);
				}
				x2f1.step(saw, x2G1, 0.35f);
				x2f2.step(saw, x2G2, 0.4f);
				float amp = std::min(1.f, 1.2f * av) * g;
				float y = amp * (x2f1.band + 0.7f * x2f2.band + 0.3f * x2Bright * noise.next() * std::min(1.f, av));
				// (fusion 6) At its family's level: it sat 6.4 dB under the SYNTH
				// family (its sound comes in bursts); raised, its peaks rounded by
				// a soft saturation of its own (the peak stays under the family's),
				// before the velocity, which keeps its whole range.
				return oEnv * kScratchSat * lib::fastTanh(kScratchGain * y / kScratchSat);
			}
			default: return 0.f;
		}
	}
