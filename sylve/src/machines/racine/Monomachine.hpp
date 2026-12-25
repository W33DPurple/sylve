#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs): MONOMACH, the machines of the
// Elektron Monomachine (SFX-6, 2004) in one engine, the MODEL a switch:
// SuperWave SAW, PULSE, ENS; SID; DigiPRO WAVE, DDRW, DENS; FM+ STAT, PAR, DYN;
// VO-6. A source: the filter after it is the sound's.
//
// Sources (ref/moteurs/monomachine/SOURCES.md):
//   [M] Elektron, "Monomachine User's Manual", appendix A, machine reference
//       (printed on manualsdir.com, pages 125 to 133 of that site).
//   [S] Sound On Sound, "Elektron Monomachine": the three subs of SAW, the bit and
//       rate reductions.
// What they give and is kept, by model (T1, T2, Width, Extra, Motion):
//   SAW    [M] a saw, two unison saws at +-UNIW (UNIL, T1), two more at twice that
//          (UNIX, the top half of T1: it needs UNIL first); [S] three subs: a square
//          an octave down (T2), sines one and two octaves down (Extra).
//   PULSE  [M] three pulses of one width (T1; the centre is a square) + two sine
//          subs (Extra); UNIL T2; PWAD the sweep of the width (Motion), started again
//          at the note (PWRS: PhaseRst).
//   ENS    [M] up to four notes (6/5, 5/4, 4/3, 3/2 just), each of TWO saws that
//          join, "ranging from saw tooth through square to spikes" (T1), a chorus
//          (T2 its level, Motion its width).
//   SID    [M] pulse, mixed, saw, triangle, noise (Width); ring, sync or both (Extra)
//          by a second frequency (T2); the pulse's sweep (Motion).
//   WAVE   [M] 32 waves of 512 samples and 12 bits, each passing into the next (T1),
//          swept (Motion); a hard sync (T2).
//   DDRW   [M] two waves (T1, T2), their mix (Extra), their distance in pitch (Width).
//   DENS   [M] ENS on one of those waves.
//   STAT   [M] two modulators on a carrier: 1FRQ among listed ratios (T1), 1FIN
//          (Width), 1ENV (T2), feedback of 1 (Motion), 2VOL whose top brings a
//          feedback of amplitude (Extra).
//   PAR    [M] three copies of one pair: their listed ratios (T1), 1-2ENV (T2), TONE
//          (Width), 3ENV (Extra).
//   DYN    [M] continuous frequencies, 1FRQ linear (T1), 2FRQ exponential (Motion),
//          1VOL with its feedback (T2), 1FEN the envelope of 1FRQ (Width), 2ENV (Extra).
//   VO-6   [M] a voicing source from pulse to white noise (VOIC, Width), two formants
//          (VOC1 T1, VOC2 T2), a consonant before the vowel (CONS, Extra), its
//          length (CLEN, Motion).
// DPRO-BBOX (24 samples of drums) is left out: no sample is copied.
// (est.): the 32 waves (ours, worked out below from their harmonics: none of
// Elektron's), the listed ratios, every span and speed, the eight chords, the
// consonants, what Motion does on SAW, STAT, PAR, and Bits on all of them.
#include "BasseParts.hpp"

namespace racine {

namespace mono {
enum Model : int { SAW, PULSE, ENS, SID, WAVE, DDRW, DENS, STAT, PAR, DYN, VO6, kModels };

constexpr int kWaves = 32, kSize = 512, kLevels = 9;
constexpr int kTop[kLevels] = {255, 170, 113, 75, 42, 21, 10, 4, 1};
/// The 32 waves, a copy per band so that none folds, 12 bits each.
struct Tables {
	float w[kWaves][kLevels][kSize + 1];
	Tables() {
		static float amp[kWaves][256];
		basse::Noise dice;
		for (int n = 0; n < kWaves; n++)
			for (int h = 1; h < 256; h++) {
				const float x = static_cast<float>(h);
				float a = 0.f;
				const int fam = n / 4, v = n % 4;
				auto peak = [&](float at, float wide) { return std::exp(-(x - at) * (x - at) / (2.f * wide * wide)); };
				switch (fam) {
					case 0:  // the plain ones: sine, triangle, square, saw
						a = v == 0 ? (h == 1 ? 1.f : 0.f) : v == 1 ? (h & 1 ? 1.f / (x * x) : 0.f) : v == 2 ? (h & 1 ? 1.f / x : 0.f) : 1.f / x;
						break;
					case 1: {  // pulses: 30, 18, 9, 4 %
						static constexpr float kPw[4] = {0.3f, 0.18f, 0.09f, 0.04f};
						a = std::fabs(basse::sine(0.5f * x * kPw[v])) / x;
						break;
					}
					case 2: {  // drawbars
						static constexpr int kBar[4][5] = {{1, 2, 4, 8, 16}, {1, 3, 6, 9, 12}, {1, 2, 3, 5, 10}, {2, 3, 4, 7, 14}};
						for (int k = 0; k < 5; k++)
							if (h == kBar[v][k])
								a = 1.f - 0.14f * static_cast<float>(k);
						break;
					}
					case 3: {  // one voice held, brighter and brighter
						static constexpr float kAt[4] = {4.f, 8.f, 14.f, 24.f};
						a = 0.5f / x + 0.9f * peak(kAt[v], 0.18f * kAt[v] + 0.6f);
						break;
					}
					case 4:  // two peaks: vowels
						a = 0.4f / x + 0.8f * peak(3.f + 2.f * static_cast<float>(v), 0.9f) + 0.5f * peak(19.f - 3.f * static_cast<float>(v), 1.6f);
						break;
					case 5:  // metal: one harmonic in 3, 5, 7, 11
					{
						static constexpr int kGap[4] = {3, 5, 7, 11};
						a = h == 1 ? 0.8f : ((h % kGap[v]) == 1 || (h % kGap[v]) == kGap[v] - 1 ? 1.f / std::sqrt(x) : 0.f);
						break;
					}
					case 6:  // buzz: as many equal harmonics as it is long
						a = h <= (6 << v) ? 1.f / std::sqrt(std::sqrt(x)) : 0.f;
						break;
					default:  // thrown, denser and denser
						a = (0.5f + 0.5f * dice.next()) < 0.2f + 0.2f * static_cast<float>(v) || h == 1 ? (0.5f + 0.5f * std::fabs(dice.next())) / std::sqrt(x) : 0.f;
						break;
				}
				amp[n][h] = a;
			}
		static float sn[kSize];
		for (int i = 0; i < kSize; i++)
			sn[i] = static_cast<float>(std::sin(6.283185307179586 * i / kSize));
		static float raw[kSize];
		for (int n = 0; n < kWaves; n++) {
			float e = 0.f;
			for (int h = 1; h < 256; h++)
				e += 0.5f * amp[n][h] * amp[n][h];
			const float g = 0.5f / std::sqrt(e);
			for (int l = 0; l < kLevels; l++) {
				for (float& v : raw)
					v = 0.f;
				for (int h = 1; h <= kTop[l]; h++) {
					const float a = g * amp[n][h];
					if (a == 0.f)
						continue;
					// phases spread on the peaky ones (Schroeder), in step on the plain ones
					const int ph = n < 8 ? 0 : (h * (h - 1) * 5) & (kSize - 1);
					for (int i = 0; i < kSize; i++)
						raw[i] += a * sn[(i * h + ph) & (kSize - 1)];
				}
				for (int i = 0; i < kSize; i++)
					w[n][l][i] = std::round(raw[i] * 700.f) * (1.f / 700.f);  // +-2.9 over 4096 steps
				w[n][l][kSize] = w[n][l][0];
			}
		}
	}
	static const Tables& get() {
		static const Tables t;
		return t;
	}
};
/// The tables, built now (the UI thread).
inline void warm() { Tables::get(); }

/// The listed ratios of STAT and PAR (est.).
constexpr float kRatio[16] = {0.25f, 0.5f, 1.f, 1.5f, 2.f, 2.5f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 11.f, 13.f, 16.f};
/// ENS and DENS: notes 2 to 4 (est., from the just intervals of [M]).
constexpr float kChord[8][3] = {{2.f, 0.5f, 4.f},           {1.5f, 2.f, 3.f},          {1.2f, 1.5f, 2.f},     {1.25f, 1.5f, 2.f},
                                {4.f / 3.f, 1.5f, 2.f},     {1.2f, 1.5f, 1.8f},        {1.25f, 1.5f, 1.875f}, {4.f / 3.f, 16.f / 9.f, 2.f}};

/// A wave read, its bits kept.
struct Reader {
	float t = 0.f;
	basse::Edge e;
	void reset(float at = 0.f) {
		t = at;
		e.reset();
	}
	static float at(const Tables& T, float t, float wave, int l) {
		const float p = basse::clamp01(wave) * (kWaves - 1);
		int a = static_cast<int>(p);
		a = a > kWaves - 2 ? kWaves - 2 : a;
		const float f = p - static_cast<float>(a), x = t * kSize;
		int i = static_cast<int>(x);
		i = i < 0 ? 0 : (i >= kSize ? kSize - 1 : i);
		const float d = x - static_cast<float>(i);
		const float *A = T.w[a][l], *B = T.w[a + 1][l];
		const float y = A[i] + d * (A[i + 1] - A[i]);
		return f > 0.f ? y + f * (B[i] + d * (B[i + 1] - B[i]) - y) : y;
	}
	float process(const Tables& T, float inc, float wave, bool sync = false, float syncX = 0.f) {
		inc = basse::clamp(inc, 0.f, 0.45f);
		int l = 0;
		while (l < kLevels - 1 && inc * static_cast<float>(kTop[l]) > 0.5f)
			l++;
		if (sync && inc > 0.f) {
			float tr = t + inc * (1.f - syncX);
			tr -= std::floor(tr);
			t = syncX * inc;
			e.step(at(T, 0.f, wave, l) - at(T, tr, wave, l), syncX);
		}
		else {
			t += inc;
			t -= std::floor(t);
		}
		return e.out(at(T, t, wave, l));
	}
};

/// A two-pole peak for the formants.
struct Peak {
	float s1 = 0.f, s2 = 0.f;
	void reset() { s1 = s2 = 0.f; }
	float process(float x, float g, float k) {
		const float h = (x - (k + g) * s1 - s2) / (1.f + g * (k + g)), b = g * h + s1, l = g * b + s2;
		s1 = g * h + b;
		s2 = g * b + l;
		return k * b;
	}
};

/// The chorus of ENS and DENS: one line, two taps that swing apart.
struct Chorus {
	static constexpr int kLen = 4096;
	float d[kLen] = {};
	int at = 0;
	float lfo = 0.f;
	void reset() {
		std::memset(d, 0, sizeof(d));
		at = 0;
		lfo = 0.f;
	}
	float tap(float back) const {
		const int i = static_cast<int>(back);
		const float f = back - static_cast<float>(i);
		const float a = d[(at - i) & (kLen - 1)], b = d[(at - i - 1) & (kLen - 1)];
		return a + f * (b - a);
	}
	float process(float x, float level, float width, float sr) {
		at = (at + 1) & (kLen - 1);
		d[at] = x;
		lfo += 0.55f / sr;
		lfo -= std::floor(lfo);
		const float ms = 0.001f * (sr > 192000.f ? 192000.f : sr), w = 0.3f + 4.5f * width;
		const float a = tap(ms * (7.f + w * basse::sine(lfo))), b = tap(ms * (8.5f + w * basse::sine(lfo + 0.37f)));
		return (x + 0.75f * level * (a + b)) / (1.f + 0.45f * level);
	}
};
}  // namespace mono

constexpr const char* kMonoModelSteps = "SW SAW|SW PULSE|SW ENS|SID|DP WAVE|DP DDRW|DP DENS|FM STAT|FM PAR|FM DYN|VO-6";

struct MonomachineSource {
	basse::Osc o[8];
	mono::Reader rd[4];
	mono::Peak pk[4];
	mono::Chorus chorus;
	basse::Noise noise;
	basse::Dc dc;
	halfband::Down2<halfband::Hb4> sidA;
	halfband::Down2<> sidB;
	float sr = 48000.f;
	float p[8] = {};     // the sines and the modulators
	float lfo = 0.f, fb1 = 0.f, fb2 = 0.f, sidT = 0.f, sidM = 0.f, sidHeld = 0.f;
	float held = 0.f, hold = 1.f, age = 10.f, consAt = 0.f;
	int model = -1;
	float seamWas = 0.f, seam = 0.f, outLast = 0.f, raw = 0.f;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
	}
	void phases() {
		static constexpr float kAt[8] = {0.f, 0.31f, 0.67f, 0.13f, 0.83f, 0.47f, 0.f, 0.f};
		for (int i = 0; i < 8; i++) {
			o[i].reset(kAt[i]);
			p[i] = 0.f;
		}
		for (int i = 0; i < 4; i++)
			rd[i].reset(model == mono::DDRW || model == mono::WAVE ? 0.f : kAt[i]);
		raw = lfo = fb1 = fb2 = sidT = sidM = sidHeld = 0.f;
		held = 0.f;
		hold = 1.f;
		noise.reset();
	}
	void reset() {
		phases();
		for (mono::Peak& k : pk)
			k.reset();
		chorus.reset();
		sidA.reset();
		sidB.reset();
		dc.reset();
		age = 10.f;
		model = -1;
		seam = outLast = 0.f;
	}
	void start(bool fixed) {
		if (fixed) {
			phases();
			chorus.lfo = 0.f;
		}
		age = 0.f;
	}
	float turn(int i, float inc) {
		p[i] += basse::clamp(inc, 0.f, 0.49f);
		p[i] -= std::floor(p[i]);
		return p[i];
	}
	float subs(float inc, float extra) {
		const float a = basse::clamp01(2.f * extra), b = basse::clamp01(2.f * extra - 1.f);
		return 0.9f * (a * basse::sine(turn(6, 0.5f * inc)) + b * basse::sine(turn(7, 0.25f * inc)));
	}
	/// The two saws of ENS that join [M]: a saw, a square at the middle, spikes at the top.
	float pair(int i, float inc, float t1) {
		const float x = basse::clamp01(t1), both = basse::clamp01(2.f * x), w = 0.5f - 0.47f * basse::clamp01(2.f * x - 1.f);
		// saw less the same saw slid = a pulse of that width
		return o[i].process(inc, 1.f - both, 0.f, -0.8f * both, w);
	}
	/// One sample of SID, four steps of its counter.
	float sid(float inc, float pw, int wave, int mod, float ratio) {
		const float si = 0.25f * inc, mi = 0.25f * inc * ratio;
		float s[4];
		for (float& v : s) {
			sidM += mi;
			const bool wrap = sidM >= 1.f;
			sidM -= std::floor(sidM);
			const float t0 = sidT;
			sidT += si;
			sidT -= std::floor(sidT);
			if (wrap && (mod & 2))
				sidT = 0.f;
			const bool flip = (mod & 1) && sidM >= 0.5f;
			const int c = static_cast<int>(sidT * 4096.f) & 4095;  // twelve bits, as the chip's
			const int pu = sidT < pw ? 4095 : 0, sw = c, tr = ((c & 2048) ? ~c : c) << 1 & 4095;
			int y;
			switch (wave) {
				case 0: y = pu; break;
				case 1: y = pu & sw & (sw << 1 | 1024); break;  // MIXED: the outputs tied together (est.)
				case 2: y = sw; break;
				case 3: y = tr; break;
				default:
					if (static_cast<int>(t0 * 16.f) != static_cast<int>(sidT * 16.f))
						sidHeld = 2048.f + 2047.f * noise.next();
					y = static_cast<int>(sidHeld);
					break;
			}
			if (flip)
				y ^= 4095;  // the ring turns the wave over
			v = static_cast<float>(y - 2048) * (1.f / 2048.f);
		}
		const float a = sidA.process(s[0], s[1]), b = sidA.process(s[2], s[3]);
		return sidB.process(a, b);
	}
	/// Volts. `t1`, `t2`, `width`, `extra`, `motion`, `bits` 0..1; `fe` the filter contour, 0..1.
	float process(float hz, int want, float t1, float t2, float width, float extra, float motion, float bits, float fe) {
		using namespace mono;
		want = want < 0 ? 0 : (want >= kModels ? kModels - 1 : want);
		if (want != model) {
			if (model >= 0) {
				seamWas = outLast;
				seam = 1.f;
			}
			model = want;
			phases();
			for (Peak& k : pk)
				k.reset();
		}
		t1 = basse::clamp01(t1);
		t2 = basse::clamp01(t2);
		width = basse::clamp01(width);
		extra = basse::clamp01(extra);
		motion = basse::clamp01(motion);
		fe = basse::clamp(fe, 0.f, 1.5f);
		const float dt = 1.f / sr, inc = basse::clamp(hz * dt, 0.f, 0.4f);
		age += dt;
		// the sweeps: 0.08 to 8 Hz, faster and faster [M]
		lfo += 0.08f * basse::exp2(6.6f * motion) * dt;
		lfo -= std::floor(lfo);
		float y = 0.f;
		switch (model) {
			case SAW: {
				const float uniL = basse::clamp01(2.f * t1), uniX = basse::clamp01(2.f * t1 - 1.f);
				const float w = (45.f * width * width + 14.f * motion * (1.f + basse::sine(lfo))) / 1200.f;
				const float up = basse::exp2(w), up2 = up * up;
				y = o[0].process(inc, 1.f, 0.f, 0.f, 0.5f);
				y += 0.8f * uniL * (o[1].process(inc * up, 1.f, 0.f, 0.f, 0.5f) + o[2].process(inc / up, 1.f, 0.f, 0.f, 0.5f));
				y += 0.8f * uniX * (o[3].process(inc * up2, 1.f, 0.f, 0.f, 0.5f) + o[4].process(inc / up2, 1.f, 0.f, 0.f, 0.5f));
				y += 0.8f * t2 * o[5].process(0.5f * inc, 0.f, 0.f, 1.f, 0.5f) + subs(inc, extra);
				y *= 1.25f / (1.f + 0.35f * uniL + 0.25f * uniX + 0.4f * t2 + 0.4f * extra);
				break;
			}
			case PULSE: {
				const float pw = basse::clamp(0.5f - 0.46f * t1 + 0.4f * basse::clamp01(4.f * motion) * 0.5f * (basse::triangle(lfo) + 1.f), 0.03f, 0.95f);
				const float up = basse::exp2(45.f * width * width / 1200.f);
				y = o[0].process(inc, 0.f, 0.f, 1.f, pw);
				y += 0.8f * t2 * (o[1].process(inc * up, 0.f, 0.f, 1.f, pw) + o[2].process(inc / up, 0.f, 0.f, 1.f, pw));
				y += subs(inc, extra);
				y *= 0.9f / (1.f + 0.4f * t2 + 0.4f * extra);
				break;
			}
			case ENS:
			case DENS: {
				const float* c = kChord[static_cast<int>(width * 7.999f)];
				const Tables& T = Tables::get();
				y = model == ENS ? pair(0, inc, t1) : 1.2f * rd[0].process(T, inc, t1);
				for (int i = 0; i < 3; i++)
					y += extra * (model == ENS ? pair(i + 1, inc * c[i], t1) : 1.2f * rd[i + 1].process(T, inc * c[i], t1));
				y *= 1.05f / (1.f + 0.75f * extra);
				y = chorus.process(y, t2, motion, sr);
				break;
			}
			case SID: {
				static constexpr int kMod[4] = {0, 1, 2, 3};
				const int mod = extra < 0.25f ? 0 : kMod[1 + static_cast<int>(basse::clamp((extra - 0.25f) * 4.f, 0.f, 2.99f))];
				const float pw = basse::clamp(0.5f - 0.46f * t1 + 0.4f * basse::clamp01(4.f * motion) * 0.5f * (basse::triangle(lfo) + 1.f), 0.02f, 0.97f);
				y = 1.1f * sid(inc, pw, static_cast<int>(width * 4.999f), mod, 0.5f * basse::exp2(4.f * t2));
				break;
			}
			case WAVE: {
				const Tables& T = Tables::get();
				float w = t1 + (motion > 0.f ? basse::clamp01(4.f * motion) * 0.16f * (basse::triangle(lfo) + 1.f) : 0.f);
				w = w > 1.f ? 2.f - w : w;
				const bool on = t2 > 0.02f;
				p[0] += inc;  // the master of the hard sync is the note, the wave runs over it
				const bool wrap = p[0] >= 1.f;
				p[0] -= std::floor(p[0]);
				const float x = inc > 0.f ? p[0] / inc : 0.f, slave = on ? inc * basse::exp2(3.f * t2) : inc;
				y = rd[0].process(T, slave, w, on && wrap, x);
				if (extra > 0.001f)
					y += extra * rd[1].process(T, slave * basse::exp2(width / 12.f), w, on && wrap, x);
				y *= 1.9f / (1.f + 0.45f * extra);
				break;
			}
			case DDRW: {
				const Tables& T = Tables::get();
				float w = t1 + (motion > 0.f ? basse::clamp01(4.f * motion) * 0.16f * (basse::triangle(lfo) + 1.f) : 0.f);
				w = w > 1.f ? 2.f - w : w;
				const float a = rd[0].process(T, inc, w), b = rd[1].process(T, inc * basse::exp2(width / 12.f), t2);
				y = 1.9f * ((1.f - extra) * a + extra * b) / (1.f - 0.6f * extra * (1.f - extra));
				break;
			}
			case STAT: {
				const float r1 = kRatio[static_cast<int>(t1 * 15.999f)] * basse::exp2(width * width / 12.f);
				const float env = 0.3f + 0.7f * fe, amFb = basse::clamp01(2.f * extra - 1.f);
				const float m1 = basse::sine(turn(1, inc * r1) + 0.22f * motion * (fb1 + fb2));
				fb2 = fb1;
				fb1 = m1;
				const float m2 = basse::sine(turn(2, inc * 3.f)) * (1.f + amFb * raw * 0.2f);
				y = 1.35f * basse::sine(turn(0, inc) + 0.9f * t2 * t2 * env * m1 + 0.35f * extra * m2);
				break;
			}
			case PAR: {
				const int i = static_cast<int>(t1 * 10.999f);
				const float env = 1.f - motion + 1.6f * motion * fe, tone = 0.15f + 0.85f * width;
				const float a = basse::sine(turn(1, inc * kRatio[i])), b = basse::sine(turn(2, inc * kRatio[i + 2])), c = basse::sine(turn(3, inc * kRatio[i + 5]));
				const float t = turn(0, inc), k = 0.55f * t2 * env;
				y = 0.75f * (basse::sine(t + k * a) + basse::sine(t + k * tone * b) + basse::sine(t + 0.7f * extra * env * tone * c));
				break;
			}
			case DYN: {
				const float r1 = 0.1f + 9.9f * t1 * t1 + 6.f * width * width * fe * fe;
				const float amFb = basse::clamp01(2.f * t2 - 1.f);
				const float m1 = basse::sine(turn(1, inc * r1)) * (1.f + amFb * raw * 0.25f);
				const float m2 = basse::sine(turn(2, inc * 0.25f * basse::exp2(6.f * motion)) + 0.18f * extra * (fb1 + fb2));
				fb2 = fb1;
				fb1 = m2;
				y = 1.35f * basse::sine(turn(0, inc) + 0.8f * t2 * m1 + 0.6f * extra * (0.3f + 0.7f * fe) * m2);
				break;
			}
			default: {  // VO-6
				const float glot = o[0].process(inc, 0.7f, 0.f, 0.5f, 0.14f), hiss = noise.next();
				float src = (1.f - width) * glot + 0.9f * width * hiss;
				float f1 = 230.f * basse::exp2(1.95f * t1), f2 = 560.f * basse::exp2(2.3f * t2), burst = 0.f;
				static constexpr struct {
					float hiss, at, gap;  // the noise, its place (Hz), the silence before (0..1 of the length)
				} kCons[8] = {{0.f, 0.f, 0.f},      {1.f, 6500.f, 0.f},  {1.1f, 2700.f, 0.f}, {0.8f, 4200.f, 0.f},  // -, S, SH, F
				              {1.6f, 4600.f, 0.55f}, {1.7f, 1700.f, 0.55f}, {0.f, 260.f, 0.f},   {0.f, 420.f, 0.f}};   // T, K, M, R
				const int cons = static_cast<int>(extra * 7.999f);
				const float len = 0.03f + 0.22f * motion;
				if (cons && age < len) {
					const float u = age / len;
					const auto& c = kCons[cons];
					if (c.hiss > 0.f) {
						const float in = u < c.gap ? 0.f : (c.gap > 0.f ? (1.f - u) / (1.f - c.gap) : basse::clamp01(6.f * (1.f - u)) * basse::clamp01(12.f * u));
						burst = 1.6f * c.hiss * in * pk[3].process(hiss, basse::warp(c.at, sr), 0.5f);
						src *= 0.f;
					}
					else if (cons == 6) {  // M: the mouth shut
						f1 = c.at;
						f2 = 900.f;
						src *= 0.7f;
					}
					else  // R: the tongue beats
						src *= basse::sine(age * 26.f) > 0.f ? 1.f : 0.15f;
				}
				y = 1.5f * pk[0].process(src, basse::warp(f1, sr), 0.16f) + 1.15f * pk[1].process(src, basse::warp(f2, sr), 0.11f)
				    + 0.5f * pk[2].process(src, basse::warp(2900.f, sr), 0.1f) + 0.09f * src;
				y = 2.6f * y + burst;
				break;
			}
		}
		if (!std::isfinite(y)) {
			reset();
			return 0.f;
		}
		static constexpr float kGain[kModels] = {1.f, 0.72f, 0.82f, 0.42f, 0.56f, 0.56f, 0.95f, 0.47f, 0.28f, 0.48f, 1.9f};  // set by the bench
		raw = basse::clamp(4.f * y, -8.f, 8.f);
		y = basse::clamp(4.f * kGain[model] * y, -14.f, 14.f);
		if (bits > 0.003f) {  // 12 bits down to 2, the rate down to 1.5 kHz [S]
			const float rate = 24000.f * basse::exp2(-4.f * bits);
			hold += rate * dt;
			if (hold >= 1.f) {
				hold -= std::floor(hold);
				const float q = basse::exp2(11.f - 9.5f * bits);
				held = std::round(y * 0.1f * q) / (0.1f * q);
			}
			y = held;
		}
		outLast = y;
		if (seam > 0.f) {  // another model under a held note: from where it stood, 6 ms
			y += seam * seam * (3.f - 2.f * seam) * (seamWas - y);
			seam -= dt / 0.006f;
		}
		return dc.process(y);
	}
};

}  // namespace racine
