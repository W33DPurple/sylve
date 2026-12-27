#pragma once
// (lot 2412, moteurs) MICROLP: small loops, grains, glitches and taps on the
// clock, out of what is playing; after the Microcosm of Hologram Electronics.
// SHUFFLE and GLITCH cut the sound itself; GRAINS and MIST are free clouds. This
// one adds voices around it, each drawn on a step of the clock, with eleven
// ways to play them and (lot 2512) six more, variations B to D of the manual
// whose sound is another one. Pure, nothing allocated in process().
//
// What the manual gives (ref/moteurs/microcosm/SOURCES.md): the eleven effects
// and what each does (told at their case below), ACTIVITY, REPEATS, SHAPE, TIME,
// FILTER, SPACE, HOLD. (est.): the chances, the lengths, the patterns, sixteen
// voices.
#include "Parts.hpp"

namespace ins25 {

enum MicroFx11 { MC_MOSAIC, MC_SEQ, MC_GLIDE, MC_HAZE, MC_TUNNEL, MC_STRUM, MC_BLOCKS, MC_INTERRUPT, MC_ARP, MC_PATTERN, MC_WARP,
                 MC_MOSLOW, MC_MOSHIGH, MC_SUBDRONE, MC_GLIDEX, MC_PHASING, MC_ARPCRUSH, MC_COUNT };
/// What a lock, a lane, a route scale EFFECT over: the eleven of before (core::insertNormSteps).
constexpr int kMicroOld = MC_WARP + 1;
constexpr const char* kLabelsMicro[MC_COUNT] = {"MOSAIC", "SEQ", "GLIDE", "HAZE", "TUNNEL", "STRUM", "BLOCKS", "INTRUPT", "ARP", "PATTERN", "WARP",
                                                   "MOS LOW", "MOS HIGH", "SUBDRONE", "GLIDE X", "PHASING", "ARP CRSH"};
constexpr int kMicroTimes = 6;
constexpr const char* kLabelsMicroTime[kMicroTimes] = {"1/32", "1/16", "1/8T", "1/8", "1/4", "1/2"};
constexpr float kMicroBeats[kMicroTimes] = {0.125f, 0.25f, 1.f / 3.f, 0.5f, 1.f, 2.f};
constexpr const char* kLabelsHold[] = {"LIVE", "HOLD"};

struct MicroFx {
	static constexpr int kV = 16;
	static constexpr float kMemory = 10.f, kLevel = 1.f;
	struct Voice {
		double from = 0.0, at = 0.0;     // the loop's first frame, the head from there
		float len = 0.f, step = 1.f, glide = 0.f;  // frames; frames a sample; its change a sample
		int turns = 0, wait = 0, age = 0, life = 0;
		float gl = 0.f, gr = 0.f, gain = 1.f, fall = 1.f, lp = 1.f, lpBy = 0.f, sl = 0.f, sr = 0.f, edge = 1.f;
		bool on = false, hard = false;
	};
	Ring ring;
	Voice v[kV];
	SmallVerb verb;
	Rng rng;
	float sr = 48000.f, env = 0.f, slow = 0.f, norm = 1.f, room = 0.f, live = 1.f, duck = 1.f, duckTo = 1.f, cut = 1.f, ic[2][2] = {}, g = 0.5f, a1 = 0.3f, lagC = 0.f, dcG = 0.f;
	int64_t onset[8] = {}, lastStep = 0;
	int onsets = 0, sinceOnset = 0, quiet = 0, count = 0, effect = -1, phrase = 0, duckLeft = 0;
	bool started = false;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		ring.prepare(kMemory, sr);
		verb.setSampleRate(sr);
		lagC = 1.f / (0.02f * sr);
		reset();
	}
	sons4::Fed fed;
	void reset() {
		ring.clear();
		fed.reset();
		verb.reset();
		for (Voice& x : v)
			x.on = false;
		env = slow = room = 0.f;
		norm = live = duck = duckTo = cut = 1.f;
		ic[0][0] = ic[0][1] = ic[1][0] = ic[1][1] = 0.f;
		onsets = sinceOnset = quiet = count = phrase = duckLeft = 0;
		effect = -1;
		started = false;
	}
	/// A voice: a piece of `len` frames that began `back` frames ago, `turns` times, at `speed`.
	Voice* play(double back, float len, int turns, float speed, float gain, float pan, float bright, int wait = 0) {
		Voice* x = nullptr;
		for (Voice& k : v)
			if (!k.on) {
				x = &k;
				break;
			}
		if (!x)
			return nullptr;
		len = clampf(len, 0.004f * sr, 2.f * sr);
		// It must have ended before the writing comes round to its loop.
		const float slowest = std::max(0.25f, std::fabs(speed) * 0.5f), lasts = static_cast<float>(ring.size()) - 2.f * len - 0.1f * sr;
		turns = std::max(1, std::min(turns, static_cast<int>(lasts * slowest / len)));
		const double top = std::min(static_cast<double>(ring.w), static_cast<double>(ring.size()) - static_cast<double>(wait) - static_cast<double>(turns) * len / slowest) - 0.05 * sr;
		// Never ahead of the writing: a faster head starts further back.
		const double need = static_cast<double>(len) + 8.0;
		back = std::min(std::max(back, need), std::max(top, need));
		*x = Voice();
		x->from = static_cast<double>(ring.w) - back;
		x->len = len;
		x->step = speed;
		x->turns = turns;
		x->wait = wait;
		x->life = static_cast<int>(static_cast<float>(turns) * len / std::max(0.05f, std::fabs(speed)));
		if (speed < 0.f)
			x->at = static_cast<double>(len) - 1.0;
		const float p = clampf(0.5f + 0.5f * pan, 0.f, 1.f);
		x->gl = std::sqrt(1.f - p) * 1.41421f * gain;
		x->gr = std::sqrt(p) * 1.41421f * gain;
		x->lp = clampf(bright, 0.02f, 1.f);
		x->on = true;
		return x;
	}
	double since(int k) const { return static_cast<double>(ring.w - onset[(onsets - 1 - k) & 7]); }
	/// One step of the clock: what the effect draws. `st` = its length in frames.
	void draw(const float* q, float st, const sons4::Ctx& c) {
		const float act = clamp01(q[1]);
		const int reps = 1 + static_cast<int>(std::lround(15.f * q[2] * q[2]));
		phrase++;
		const float pan = 0.75f * rng.bi();
		switch (effect) {
			case MC_MOSLOW:   // (its B) all of it an octave down
			case MC_MOSHIGH:  // (its C) all of it an octave up
			case MC_MOSAIC: {  // overlapping loops at half, one, two and four times the speed
				if (!rng.chance(0.25f + 0.7f * act))
					break;
				static const float kSp[4] = {1.f, 2.f, 0.5f, 4.f};
				const int any = rng.below(1 + static_cast<int>(3.99f * act));
				const float sp = effect == MC_MOSLOW ? 0.5f : effect == MC_MOSHIGH ? 2.f : kSp[any];
				play(st * (1 + rng.below(8)), st * static_cast<float>(1 << rng.below(3)), 1 + (reps + 1) / 2, sp, sp > 3.f ? 0.45f : 0.7f, pan, 1.f);
				break;
			}
			case MC_SEQ: {  // pieces shuffled into a rhythm, each with its own filter
				if (!rng.chance(0.4f + 0.6f * act))
					break;
				const int cutIn = rng.chance(0.5f * act) ? 2 : 1;
				Voice* x = play(st * (1 + rng.below(8)), st / static_cast<float>(cutIn), std::min(cutIn * reps, 16), 1.f, 0.9f, pan, rng.chance(0.3f + 0.5f * act) ? 0.05f + 0.4f * rng.uni() : 1.f);
				if (x)
					x->hard = rng.chance(0.35f * act);
				break;
			}
			case MC_GLIDE: {  // loops whose pitch slides
				if (!rng.chance(0.2f + 0.6f * act))
					break;
				const float s0 = rng.chance(0.5f) ? 0.5f : 1.f, s1 = s0 * (rng.chance(0.5f) ? 2.f : 0.5f);
				if (Voice* x = play(st * (1 + rng.below(4)) + 2.f * st, 2.f * st, 1 + reps, s0, 0.7f, pan, 1.f)) {
					x->life = static_cast<int>(static_cast<float>(1 + reps) * 2.f * st / (0.5f * (s0 + s1)));
					x->turns = 1 << 20;
					x->glide = (s1 - s0) / static_cast<float>(x->life);
				}
				break;
			}
			case MC_GLIDEX: {  // (its D) each loop twice: one climbs as the other falls
				if (!rng.chance(0.2f + 0.5f * act))
					break;
				const double back = st * (1 + rng.below(4)) + 2.f * st;
				for (int i = 0; i < 2; i++) {
					const float s1 = i ? 2.f : 0.5f;
					if (Voice* x = play(back, 2.f * st, 1 + reps, 1.f, 0.6f, i ? 0.8f : -0.8f, 1.f)) {
						x->life = static_cast<int>(static_cast<float>(1 + reps) * 2.f * st / (0.5f * (1.f + s1)));
						x->turns = 1 << 20;
						x->glide = (s1 - 1.f) / static_cast<float>(x->life);
					}
				}
				break;
			}
			case MC_SUBDRONE: {  // (Tunnel's B) the micro loop an octave down, its light opening or closing as it turns
				const int hold = 2 + reps;
				if (phrase % hold != 1 && hold > 1)
					break;
				const float part = st / static_cast<float>(1 << rng.below(1 + static_cast<int>(1.99f * act)));
				const bool up = (phrase / hold) & 1;
				for (int i = 0; i < 2; i++)
					if (Voice* x = play(part * 1.02f, part * (i ? 1.f : 1.005f), std::max(1, static_cast<int>(0.5f * static_cast<float>(hold) * st / part)), 0.5f, 0.75f, i ? 0.6f : -0.6f, up ? 0.03f : 0.4f))
						x->lpBy = (up ? 0.37f : -0.37f) / static_cast<float>(std::max(1, x->life));
				break;
			}
			case MC_HAZE: {  // clusters of grains: a wash
				const int n = 1 + static_cast<int>(5.f * act);
				for (int i = 0; i < n; i++) {
					const float len = (0.05f + 0.15f * rng.uni()) * sr;
					play(len + rng.uni() * sr * (0.1f + 1.4f * act), len, 1 + reps / 4, rng.chance(0.2f * act) ? 2.f : 1.f, 0.5f, 0.9f * rng.bi(), 0.4f + 0.6f * rng.uni(), static_cast<int>(rng.uni() * st));
				}
				break;
			}
			case MC_TUNNEL: {  // one micro loop turned round and round, its length and light in a cycle
				const int hold = 2 + reps;
				if (phrase % hold != 1 && hold > 1)
					break;
				const float part = st / static_cast<float>(1 << rng.below(1 + static_cast<int>(2.99f * act)));
				for (int i = 0; i < 2; i++)
					play(part * 1.02f, part * (i ? 1.f : 1.005f), static_cast<int>(static_cast<float>(hold) * st / part), 1.f, 0.62f, i ? 0.8f : -0.8f, 0.1f + 0.9f * (0.5f + 0.5f * std::sin(0.7f * static_cast<float>(phrase))));
				break;
			}
			case MC_STRUM: {  // the last attacks, in a chain
				if (onsets < 1 || !rng.chance(0.35f + 0.6f * act))
					break;
				const int n = std::min(std::min(onsets, 8), 1 + static_cast<int>(4.f * act));
				const float gap = st / static_cast<float>(n + 1);
				for (int i = 0; i < n; i++)
					play(since(n - 1 - i), std::min(st, static_cast<float>(std::max(since(n - 1 - i), 256.0))), 1 + reps / 6, 1.f, 0.75f, -0.8f + 1.6f * static_cast<float>(i) / static_cast<float>(std::max(1, n - 1)), 1.f, static_cast<int>(gap * static_cast<float>(i)));
				break;
			}
			case MC_PHASING: {  // (Strum's B) the last attack in many copies whose lengths nearly agree
				if (onsets < 1 || !rng.chance(0.3f + 0.5f * act))
					break;
				const int n = 2 + static_cast<int>(3.f * act);
				const float len = std::min(st, static_cast<float>(std::max(since(0), 512.0)));
				for (int i = 0; i < n; i++)
					play(since(0), len * (1.f - 0.012f * static_cast<float>(i)), 2 + reps / 2, 1.f, 1.f / static_cast<float>(n), -0.85f + 1.7f * static_cast<float>(i) / static_cast<float>(n - 1), 1.f);
				break;
			}
			case MC_BLOCKS: {  // rearranged, with bursts of pitch
				if (!rng.chance(0.3f + 0.7f * act))
					break;
				static const float kSp[6] = {1.f, 1.f, 2.f, 0.5f, -1.f, 1.5f};
				const int cutIn = 1 << rng.below(1 + static_cast<int>(3.99f * act));
				if (Voice* x = play(st * (1 + rng.below(4)) + st, st / static_cast<float>(cutIn), std::min(cutIn, 1 + reps), kSp[rng.below(2 + static_cast<int>(4.f * act))], 0.85f, pan, 1.f))
					x->fall = 0.9f;
				break;
			}
			case MC_INTERRUPT: {  // the sound itself, broken into now and then
				if (!rng.chance(0.08f + 0.6f * act))
					break;
				static const float kSp[4] = {1.f, 2.f, -1.f, 0.5f};
				const int cutIn = 2 << rng.below(3);
				if (play(st * (1 + rng.below(3)), st / static_cast<float>(cutIn), std::min(cutIn, 1 + reps), kSp[rng.below(4)], 1.f, 0.3f * pan, 1.f))
					duckLeft = static_cast<int>(st * static_cast<float>(std::min(cutIn, 1 + reps)) / static_cast<float>(cutIn));
				break;
			}
			case MC_ARPCRUSH:  // (its D) the same, crushed
			case MC_ARP: {  // the last attack as an arpeggio, in Core's scale
				if (onsets < 1 || !rng.chance(0.45f + 0.55f * act))
					break;
				static const int kDeg[8] = {0, 2, 4, 7, 4, 9, 7, 11};
				const int wide = 3 + static_cast<int>(5.f * act), deg = kDeg[phrase % wide];
				const float semis = static_cast<float>(sons4::scaleInterval(static_cast<float>(c.root), deg, c.root, c.mood));
				const float sp = std::exp2(semis / 12.f), len = std::min(st * sp, static_cast<float>(std::max(since(0), 512.0)));
				if (Voice* x = play(since(0), len, std::max(1, reps / 5), sp, 0.8f / std::sqrt(sp), pan, 1.f))
					x->hard = effect == MC_ARPCRUSH;
				break;
			}
			case MC_PATTERN:  // four taps in a rhythm
			case MC_WARP: {   // taps that each have their filter and their pitch
				static const uint8_t kOn[4][4] = {{3, 6, 11, 14}, {2, 5, 8, 13}, {4, 7, 10, 12}, {1, 6, 9, 15}};
				const int row = (phrase / 16) & 3, n = 1 + static_cast<int>(3.99f * act);
				const bool warp = effect == MC_WARP;
				for (int i = 0; i < n; i++) {
					const float far = static_cast<float>(kOn[row][i]) * 0.5f;
					// Each tap is the step that was `far` steps ago, and its echoes after it.
					static const float kSp[4] = {1.f, 2.f, 0.5f, 1.5f};
					const float sp = warp ? kSp[(i + phrase / 4) & 3] : 1.f;
					const float gain = 0.75f * std::pow(0.35f + 0.6f * q[2], 0.5f * far);
					if (gain > 0.02f)
						play(st * (far + 1.f), st * std::min(1.f, sp), 1, sp, gain, -0.8f + 0.53f * static_cast<float>(i), warp ? 0.06f + 0.24f * static_cast<float>((i * 3 + phrase / 8) & 3) : 1.f);
				}
				break;
			}
			default: break;
		}
	}
	/// q: EFFECT, ACTIVITY, REPEATS, TIME, FILTER, SHAPE, SPACE, HOLD.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		const bool hold = fed.ok(l, r, static_cast<int>(sr), sr) && q[7] > 0.5f;
		live += ((hold ? 0.f : 1.f) - live) * lagC;
		if (!hold || live > 0.01f)
			ring.put(l * live, r * live);
		// The attacks: a fast level that passes a slow one.
		const float a = std::fabs(l) + std::fabs(r);
		env += (a - env) * (a > env ? 0.02f : 1.f / (0.02f * sr));
		slow += (env - slow) * (1.f / (0.06f * sr));
		sinceOnset++;
		quiet = env > 0.02f ? 0 : std::min(quiet + 1, 1 << 28);
		if (env > 1.6f * slow + 0.15f && sinceOnset > static_cast<int>(0.06f * sr) && live > 0.5f) {
			sinceOnset = 0;
			onset[onsets & 7] = ring.w - static_cast<int64_t>(0.004f * sr);
			onsets++;
			if (onsets >= 1024)
				onsets -= 512;  // the same place in the eight
		}
		const int want = sons4::pos(q[0], MC_COUNT);
		if (want != effect) {
			effect = want;
			phrase = 0;
			for (Voice& x : v)  // what sounds ends in 10 ms
				if (x.on)
					x.life = std::min(x.life, x.age + static_cast<int>(0.01f * sr));
		}
		const float beats = kMicroBeats[sons4::pos(q[3], kMicroTimes)];
		const int64_t step = static_cast<int64_t>(std::floor(c.beats / static_cast<double>(beats) + 1e-6));
		if (!started || step != lastStep) {
			// The ones that play the last attacks stop some beats after the music (REPEATS: 1 to 8); HOLD goes on.
			const bool over = (effect == MC_STRUM || effect == MC_ARP || effect == MC_PHASING || effect == MC_ARPCRUSH) && !hold && static_cast<float>(quiet) > (1.f + 7.f * clamp01(q[2])) * 60.f / std::max(c.bpm, 20.f) * sr;
			if (started && !over)
				draw(q, std::min(beats * 60.f / std::max(c.bpm, 20.f), 2.f) * sr, c);
			started = true;
			lastStep = step;
		}
		// SHAPE: struck and short, even, or swelling.
		const float sh = clamp01(q[5]);
		float x = 0.f, y = 0.f, sum = 0.f;
		const float edge = 1.f / (0.004f * sr);
		for (Voice& k : v) {
			if (!k.on)
				continue;
			if (k.wait > 0) {
				k.wait--;
				k.from += live > 0.5f ? 1.0 : 0.0;  // its place in the music does not move while it waits
				continue;
			}
			const float u = static_cast<float>(k.age) / static_cast<float>(std::max(1, k.life));
			// The voice's own contour, and the seam of each turn (4 ms).
			const float down = 1.f - u;
			float e = sh < 0.5f ? 1.f + (1.f - 2.f * sh) * (down * down * down * down - 1.f) : 1.f + (2.f * sh - 1.f) * (u * u - 1.f) * 1.f;
			e *= std::min(1.f, std::min(static_cast<float>(k.age) * edge, static_cast<float>(k.life - k.age) * edge));
			const float in = static_cast<float>(k.at), fast = std::max(0.05f, std::fabs(k.step));
			e *= std::min(1.f, std::min((in + 1.f) / fast, (k.len - in) / fast) * edge);
			e = std::max(e, 0.f);
			float p, s;
			ring.read(k.from + k.at, p, s);
			if (k.hard) {  // crushed
				p = std::round(p * 1.6f) * 0.625f;
				s = std::round(s * 1.6f) * 0.625f;
			}
			k.lp = clampf(k.lp + k.lpBy, 0.02f, 1.f);
			k.sl += k.lp * (p - k.sl);
			k.sr += k.lp * (s - k.sr);
			x += e * k.gain * k.gl * k.sl;
			y += e * k.gain * k.gr * k.sr;
			sum += e * e * k.gl * k.gl;
			k.at += static_cast<double>(k.step);
			k.step += k.glide;
			if (k.at >= static_cast<double>(k.len) || k.at < 0.0) {
				k.at += k.step > 0.f ? -static_cast<double>(k.len) : static_cast<double>(k.len);
				k.gain *= k.fall;
				if (--k.turns <= 0)
					k.on = false;
			}
			if (++k.age >= k.life)
				k.on = false;
		}
		const float nTo = 1.f / std::sqrt(std::max(1.f, sum));
		norm += (nTo - norm) * lagC;
		x *= norm;
		y *= norm;
		if (effect == MC_INTERRUPT) {  // the dry is inside, and gives way
			duckTo = duckLeft > 0 ? 0.f : 1.f;
			if (duckLeft > 0)
				duckLeft--;
		}
		else {
			duckTo = 0.f;
			duckLeft = 0;
		}
		duck += (duckTo - duck) * (1.f / (0.003f * sr));
		x += duck * l;
		y += duck * r;
		// FILTER: a resonant low-pass at the end, open at the top.
		if ((count++ & 15) == 0) {
			cut += (clamp01(q[4]) - cut) * 16.f * lagC;
			g = std::tan(sons4::kPi * std::min(60.f * std::exp2(8.4f * cut), 0.45f * sr) / sr);
			a1 = 1.f / (1.f + g * (g + 0.55f));
		}
		const float wet = clamp01((1.f - cut) * 30.f);
		float* o[2] = {&x, &y};
		for (int i = 0; i < 2; i++) {
			const float hp = (*o[i] - (0.55f + g) * ic[i][0] - ic[i][1]) * a1, v1 = g * hp, bp = v1 + ic[i][0], v2 = g * bp, lp = v2 + ic[i][1];
			ic[i][0] = bp + v1;
			ic[i][1] = lp + v2;
			*o[i] += wet * (lp - *o[i]);
		}
		room += (clamp01(q[6]) - room) * lagC;
		if (room > 0.0005f) {
			float a2, b2;
			verb.process(x, y, 0.4f + 0.55f * room, 0.6f, a2, b2);
			x += room * (0.9f * a2 - 0.35f * x);
			y += room * (0.9f * b2 - 0.35f * y);
		}
		l = kLevel * x;
		r = kLevel * y;
	}
};

}  // namespace ins25
