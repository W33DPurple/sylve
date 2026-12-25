#pragma once
// The Downtempo family of the insert (2026-11-17, lot "Dekel"): three effects
// for downtempo in the manner of Dekel, appended after the Dynamics.
//
//   BOUNCE   a drop that bounces: each attack heard is caught (a grain of
//            GRAIN ms, with 3 ms before the attack) and played again as a
//            ball bounces: the first bounce RATE after it (on the tempo), the
//            next ones closer and quieter (DAMP), each PITCH lower or higher,
//            darker (TONE), from side to side (SPREAD). Made on the UI thread
//            when first chosen (four grains of 0.3 s). (agent sons) The first
//            bounce 7 dB under the hit, the pitch gliding within each bounce,
//            the pan settling towards the middle; a busy pattern takes over a
//            silent voice first.
//   REVERSE  the synced reverse: the sound of each window of LENGTH (1/8 ..
//            1 bar, on Core's clock) is played backwards during the next one,
//            with a crescendo (FADE) that lands on the window's end, i.e. on
//            the beat. MODE: REVERSE alone, REV+DRY, REV VERB (a short reverb
//            of the sound, its tail played backwards: the swell, over the dry),
//            (agent sons) SWELL (the sound two windows late, right after its
//            own reverse: each note sucked in by itself). FEEDBACK reverses
//            what was reversed again. Made on the UI thread when first chosen
//            (two windows of 4.1 s: about 3 MB at 48 kHz). (agent sons) A
//            steeper crescendo, REV VERB 11 dB louder, REVERSE alone +3.8 dB.
//   GROWL    moving formants on a driven sound: the house's FOLD (sine
//            folder) then the house's VOWEL (three formants), the vowel moved
//            by an LFO on the tempo (RATE 1/16 .. 1 bar) or, RATE at FOLLOW,
//            by the level of the sound; SUB keeps the fundamental under it.
//            Made with the insert (Small): a few kB. (agent sons) A crossover
//            at 120 Hz: under it the bass clean (SUB 50 % = as it came in),
//            over it the growl, its level kept whatever the sound and DRIVE.
//
// Free of <rack.hpp>. Volts in and out; nothing allocates in process().
#include "Color.hpp"
#include "Filters.hpp"

#include <vector>

namespace housefx {

/// What the three give stays under 12 V: untouched under 8 V, rounded above.
inline float dekelKnee(float y) {
	float a = std::fabs(y);
	if (a <= 8.f)
		return y;
	float k = 8.f + 4.f * std::tanh((a - 8.f) * 0.25f);
	return y < 0.f ? -k : k;
}

// --- BOUNCE ----------------------------------------------------------------------------------
constexpr const char* kLabelsBounceRate[] = {"1/32", "1/16", "1/16.", "1/8", "1/8.", "1/4", "1/4.", "1/2"};
constexpr float kBounceBeats[8] = {0.125f, 0.25f, 0.375f, 0.5f, 0.75f, 1.f, 1.5f, 2.f};
constexpr int kBounceRates = 8;

struct Bounce {
	static constexpr int kVoices = 4;
	static constexpr int kPre = 1024;  // the ring before the attack (3 ms up to 192 kHz)
	struct Voice {
		bool on = false, playing = false;
		int n = 0;              // bounces played
		float wait = 0.f;       // samples to the next bounce
		float interval = 0.f;   // samples between the last two
		int grainLen = 0, captured = 0;
		float rpos = 0.f, rate = 1.f, rateStep = 0.f, gain = 0.f, pan = 0.f;
		int played = 0, playLen = 1;
		float lpS = 0.f, lpG = 1.f;
		uint32_t age = 0;
	};
	std::vector<float> grain[kVoices];
	int grainMax = 0;
	Voice v[kVoices];
	float pre[kPre] = {};
	int preW = 0;
	Follower fast, slow;
	bool armed = true;
	int holdoff = 0;
	uint32_t clockAge = 0;
	float sr = 48000.f;

	/// Allocates: never on the audio thread.
	void setSampleRate(float rate) {
		sr = rate;
		grainMax = static_cast<int>(0.3f * rate) + 8 + kPre;
		for (auto& g : grain)
			g.assign(static_cast<size_t>(grainMax), 0.f);
		fast.set(0.001f, 0.02f, rate);
		slow.set(0.025f, 0.25f, rate);
		reset();
	}
	void reset() {
		for (auto& x : v)
			x = Voice();
		std::fill(pre, pre + kPre, 0.f);
		preW = 0;
		fast.reset();
		slow.reset();
		armed = true;
		holdoff = 0;
	}
	/// The ratio of the fast level over the slow one that is an attack.
	static float ratioOf(float sens) { return 3.f - 1.7f * clampf(sens, 0.f, 1.f); }
	/// (agent sons) The first bounce's level, then x e each (a ball's speed at
	/// each impact). Was 0.85: the first bounce -4 dB, an echo more than a ball.
	static constexpr float kFirst = 0.6f;
	/// The bounce restitution: the next interval is `e` times the last.
	static float restitution(float damp) { return 0.9f - 0.45f * clampf(damp, 0.f, 1.f); }

	void trigger(float firstSamples, float grainMs) {
		// A free voice; else the oldest one waiting between two bounces (it
		// is silent: no click); else the oldest.
		int pick = -1;
		for (int pass = 0; pass < 3 && pick < 0; pass++) {
			uint32_t oldest = 0;
			for (int i = 0; i < kVoices; i++) {
				bool fits = pass == 0 ? !v[i].on : (pass == 1 ? !v[i].playing : true);
				uint32_t a = clockAge - v[i].age;
				if (fits && (pick < 0 || a > oldest)) {
					oldest = a;
					pick = i;
				}
			}
		}
		Voice& x = v[pick];
		x = Voice();
		x.on = true;
		x.age = clockAge;
		int preRoll = std::min(kPre - 1, static_cast<int>(0.003f * sr));
		x.grainLen = std::min(grainMax - 2, preRoll + static_cast<int>(grainMs * 0.001f * sr));
		std::vector<float>& g = grain[pick];
		for (int i = 0; i < preRoll; i++)
			g[static_cast<size_t>(i)] = pre[(preW - preRoll + i) & (kPre - 1)];
		x.captured = preRoll;
		x.interval = firstSamples;
		// The attack in the grain lands RATE after the attack heard.
		x.wait = std::max(1.f, firstSamples - static_cast<float>(preRoll));
	}

	/// q: RATE, DAMP, PITCH, TONE, SPREAD, GRAIN, SENS. Wet = the sound and its bounces.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		if (!grainMax)
			return;
		clockAge++;
		float x = mono ? l : 0.5f * (l + r);
		pre[preW] = x;
		preW = (preW + 1) & (kPre - 1);
		// The attacks: the fast level jumps over the slow one.
		float fe = fast.process(x), se = slow.process(x);
		if (holdoff > 0)
			holdoff--;
		float ratio = ratioOf(q[6]);
		if (armed && holdoff == 0 && fe > 0.1f && fe > ratio * se + 0.02f) {
			float first = clock.seconds(kBounceBeats[pos(q[0], kBounceRates)]) * sr;
			trigger(std::max(first, 0.01f * sr), 20.f + 280.f * clampf(q[5], 0.f, 1.f));
			armed = false;
			holdoff = static_cast<int>(0.06f * sr);
		}
		else if (!armed && holdoff == 0 && fe <= 1.2f * se + 0.01f)
			armed = true;

		float e = restitution(q[1]);
		float semis = 3.f * bipolar(q[2]);
		float cut0 = expMap(q[3], 600.f, 18000.f);
		float spread = clampf(q[4], 0.f, 1.f);
		float ol = 0.f, orr = 0.f;
		for (int i = 0; i < kVoices; i++) {
			Voice& b = v[i];
			if (!b.on)
				continue;
			std::vector<float>& g = grain[i];
			if (b.captured < b.grainLen)
				g[static_cast<size_t>(b.captured++)] = x;
			b.wait -= 1.f;
			if (b.wait <= 0.f) {
				// A bounce: shorter, quieter, darker, the other side.
				b.n++;
				float next = b.interval * e;
				b.rate = std::exp2(clampf(semis * static_cast<float>(b.n), -24.f, 24.f) / 12.f);
				b.gain = kFirst * std::pow(e, static_cast<float>(b.n));
				// From side to side, nearer the middle as it settles.
				b.pan = spread * ((b.n & 1) ? -1.f : 1.f) * (0.35f + 0.65f * std::pow(e, static_cast<float>(b.n - 1)));
				float cut = cut0 * std::pow(0.82f, static_cast<float>(b.n - 1));
				float gg = std::tan(kPi * clampf(cut, 40.f, 0.45f * sr) / sr);
				b.lpG = gg / (1.f + gg);
				b.playLen = std::max(16, static_cast<int>(std::min(static_cast<float>(b.grainLen) / b.rate, 0.9f * next)));
				// The pitch falls on during the bounce, 0.6 of a step by its end:
				// a glide, not a staircase.
				float rateEnd = std::exp2(clampf(semis * (static_cast<float>(b.n) + 0.6f), -24.f, 24.f) / 12.f);
				b.rateStep = (rateEnd - b.rate) / static_cast<float>(b.playLen);
				b.played = 0;
				b.rpos = 0.f;
				b.playing = true;
				b.interval = next;
				b.wait = next;
				if (next < 0.006f * sr || b.gain < 0.003f || b.n > 32)
					b.wait = 1e9f;  // the last one: the voice ends with it
			}
			if (b.playing) {
				int ip = static_cast<int>(b.rpos);
				float y = 0.f;
				if (ip + 1 < b.captured) {
					float f = b.rpos - static_cast<float>(ip);
					y = g[static_cast<size_t>(ip)] + f * (g[static_cast<size_t>(ip + 1)] - g[static_cast<size_t>(ip)]);
				}
				float t = static_cast<float>(b.played);
				float edgeIn = std::min(1.f, t / (0.001f * sr));
				float tail = static_cast<float>(b.playLen) * 0.3f;
				float edgeOut = std::min(1.f, static_cast<float>(b.playLen - b.played) / std::max(1.f, tail));
				y *= b.gain * edgeIn * edgeOut;
				// The darker filter of this bounce.
				float vv = (y - b.lpS) * b.lpG;
				y = vv + b.lpS;
				b.lpS = y + vv;
				ol += y * std::min(1.f, 1.f - b.pan);
				orr += y * std::min(1.f, 1.f + b.pan);
				b.rpos += b.rate;
				b.rate += b.rateStep;
				if (++b.played >= b.playLen) {
					b.playing = false;
					if (b.wait > 1e8f)
						b.on = false;
				}
			}
		}
		if (mono) {
			l = dekelKnee(l + 0.5f * (ol + orr));
			r = l;
		}
		else {
			l = dekelKnee(l + ol);
			r = dekelKnee(r + orr);
		}
	}
};

// --- REVERSE ---------------------------------------------------------------------------------
constexpr const char* kLabelsRevLength[] = {"1/8", "1/4", "1/2", "1 BAR"};
constexpr float kRevBeats[4] = {0.5f, 1.f, 2.f, 4.f};
constexpr int kRevLengths = 4;
constexpr const char* kLabelsRevMode[] = {"REVERSE", "REV+DRY", "REV VERB", "SWELL"};
/// (agent sons) SWELL after the three of before (a patch saves the position).
enum RevMode { REV_ONLY, REV_DRY, REV_VERB, REV_SWELL, kRevModes };

/// A short Schroeder room (four combs, two all-passes a side), for REV VERB.
struct ShortVerb {
	std::vector<float> comb[4], ap[2][2];
	int cpos[4] = {}, apos[2][2] = {};
	float damp[4] = {};
	/// Allocates: never on the audio thread.
	void setSampleRate(float sr) {
		static const int kComb[4] = {1557, 1617, 1491, 1422};
		static const int kAp[2][2] = {{556, 441}, {579, 341}};
		float k = sr / 44100.f;
		for (int i = 0; i < 4; i++)
			comb[i].assign(static_cast<size_t>(std::max(8, static_cast<int>(kComb[i] * k))), 0.f);
		for (int s = 0; s < 2; s++)
			for (int i = 0; i < 2; i++)
				ap[s][i].assign(static_cast<size_t>(std::max(8, static_cast<int>(kAp[s][i] * k))), 0.f);
		reset();
	}
	void reset() {
		for (int i = 0; i < 4; i++) {
			std::fill(comb[i].begin(), comb[i].end(), 0.f);
			cpos[i] = 0;
			damp[i] = 0.f;
		}
		for (int s = 0; s < 2; s++)
			for (int i = 0; i < 2; i++) {
				std::fill(ap[s][i].begin(), ap[s][i].end(), 0.f);
				apos[s][i] = 0;
			}
	}
	void process(float x, float& l, float& r) {
		if (comb[0].empty()) {
			l = r = 0.f;
			return;
		}
		float s = 0.f;
		for (int i = 0; i < 4; i++) {
			std::vector<float>& b = comb[i];
			float y = b[static_cast<size_t>(cpos[i])];
			damp[i] = y + 0.35f * (damp[i] - y);
			b[static_cast<size_t>(cpos[i])] = 0.03f * x + 0.8f * damp[i];
			cpos[i] = (cpos[i] + 1) % static_cast<int>(b.size());
			s += y;
		}
		for (int side = 0; side < 2; side++) {
			float y = s;
			for (int i = 0; i < 2; i++) {
				std::vector<float>& b = ap[side][i];
				float d = b[static_cast<size_t>(apos[side][i])];
				float o = d - 0.5f * y;
				b[static_cast<size_t>(apos[side][i])] = y + 0.5f * o;
				apos[side][i] = (apos[side][i] + 1) % static_cast<int>(b.size());
				y = o;
			}
			(side ? r : l) = y;
		}
	}
};

struct Reverse {
	static constexpr float kMaxWindow = 4.1f;  // seconds: 1 bar down to 60 bpm
	/// REV VERB: the room's tail into the window (agent sons: was 3, the swell
	/// 12 dB under the dry, hardly heard).
	static constexpr float kVerbGain = 11.f;
	std::vector<float> buf[2];
	int size = 0;
	int64_t w = 0, readStart = 0;
	int readLen = 0, k = 0, since = 0;
	int64_t lastWin = INT64_MIN;
	float fbL = 0.f, fbR = 0.f;
	int64_t tailAt = 0;
	int tailLeft = 0, tailN = 1;
	float tailGain = 0.f, lastGain = 0.f;
	float dryG = 1.f, revG = 0.8f;
	bool modeSet = false, fadeSet = false;
	float fadeNow = 0.f;
	float modeCoef = 0.002f;
	OnePole tone[2];
	float atTone = -1.f, sr = 48000.f;
	ShortVerb verb;

	/// Allocates: never on the audio thread.
	void setSampleRate(float rate) {
		sr = rate;
		size = 2 * static_cast<int>(kMaxWindow * rate) + 64;
		buf[0].assign(static_cast<size_t>(size), 0.f);
		buf[1].assign(static_cast<size_t>(size), 0.f);
		verb.setSampleRate(rate);
		modeCoef = lagCoef(0.01f, rate);
		atTone = -1.f;
		reset();
	}
	void reset() {
		for (auto& b : buf)
			std::fill(b.begin(), b.end(), 0.f);
		w = readStart = 0;
		readLen = k = since = 0;
		lastWin = INT64_MIN;
		fbL = fbR = 0.f;
		tailLeft = 0;
		lastGain = 0.f;
		modeSet = fadeSet = false;
		fwdD = fwdWant = -1;
		fwdEnv = 1.f;
		tone[0].reset();
		tone[1].reset();
		verb.reset();
	}
	/// The crescendo of a window at `t` (0..1 of it): flat at FADE 0, t^5 at 1.
	/// (agent sons) Was t^(3 FADE): at the default (60 %) t^1.8, the reversed
	/// sound heard across the whole window, a smear more than a swell. Now
	/// t^(5 FADE^1.4): 60 % = t^2.4, 75 % = t^3.3 (the swell of the recipes).
	static float exponent(float fade) { return 5.f * std::pow(clampf(fade, 0.f, 1.f), 1.4f); }
	static float swell(float t, float fade) { return std::pow(clampf(t, 0.f, 1.f), exponent(fade)); }
	/// REVERSE alone: what it gives back of what the crescendo takes (half, in dB).
	static float onlyGain(float fade) { return std::pow(2.f * exponent(fade) + 1.f, 0.25f); }
	/// The windows of SWELL: the sound comes two windows late, right after its
	/// own reverse. Samples of the delay, and its fade when LENGTH changes it.
	int fwdD = -1, fwdWant = -1;
	float fwdEnv = 1.f;
	float fwdG = 0.f;

	/// q: LENGTH, FADE, MODE, TONE, FEEDBACK.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		if (!size)
			return;
		if (q[3] != atTone) {
			atTone = q[3];
			float hz = expMap(q[3], 500.f, 20000.f);
			tone[0].set(hz, sr);
			tone[1].set(hz, sr);
		}
		int mode = pos(q[2], kRevModes);
		// FADE moves in 10 ms too (a MOD or a lock can jump it).
		fadeNow = fadeSet ? fadeNow + (clampf(q[1], 0.f, 1.f) - fadeNow) * modeCoef : clampf(q[1], 0.f, 1.f);
		fadeSet = true;
		float dl = l, dr = mono ? l : r;
		float il = dl, ir = dr;
		if (mode == REV_VERB) {
			float vl, vr;
			verb.process(0.5f * (dl + dr), vl, vr);
			il = kVerbGain * vl;
			ir = kVerbGain * vr;
		}
		il += fbL;
		ir += fbR;
		size_t wi = static_cast<size_t>(w % size);
		buf[0][wi] = il;
		buf[1][wi] = ir;
		w++;
		since++;
		// A new window on Core's clock: the one that ended plays backwards.
		int64_t win = static_cast<int64_t>(std::floor(clock.beats / kRevBeats[pos(q[0], kRevLengths)]));
		if (win != lastWin) {
			lastWin = win;
			// A window cut short (LENGTH turned, the clock moved): what it was
			// playing fades out over 4 ms rather than stopping.
			if (readLen > 32 && k < readLen) {
				tailAt = readStart - k;
				tailGain = lastGain;
				tailN = tailLeft = std::max(1, static_cast<int>(0.004f * sr));
			}
			readLen = std::min(since, size / 2 - 4);
			since = 0;
			readStart = w - 1;
			k = 0;
		}
		float yl = 0.f, yr = 0.f;
		if (readLen > 32 && k < readLen) {
			size_t ri = static_cast<size_t>((readStart - k) % size);
			float t = static_cast<float>(k + 1) / static_cast<float>(readLen);
			float edge = std::min(1.f, std::min(static_cast<float>(k) / (0.002f * sr), static_cast<float>(readLen - k) / (0.004f * sr)));
			edge = edge * edge * (3.f - 2.f * edge);  // (agent sons) an S, no corner at the beat
			float g = swell(t, fadeNow) * edge;
			lastGain = g;
			yl = g * buf[0][ri];
			yr = g * buf[1][ri];
			k++;
		}
		if (tailLeft > 0) {
			size_t ti = static_cast<size_t>(((tailAt % size) + size) % size);
			float g = tailGain * static_cast<float>(tailLeft) / static_cast<float>(tailN);
			yl += g * buf[0][ti];
			yr += g * buf[1][ti];
			tailAt--;
			tailLeft--;
		}
		yl = tone[0].lp(yl);
		yr = tone[1].lp(yr);
		// SWELL: the sound of two windows ago, forwards, where its reverse ends.
		float fl = 0.f, fr = 0.f;
		if (mode == REV_SWELL || fwdG > 1e-4f) {
			int want = std::min(size - 8, static_cast<int>(std::lround(2.f * clock.seconds(kRevBeats[pos(q[0], kRevLengths)]) * sr)));
			if (fwdD < 0)
				fwdD = fwdWant = want;
			if (want != fwdWant)
				fwdWant = want;
			// A new delay (LENGTH, the tempo): out in 5 ms, then in.
			float step = 1.f / (0.005f * sr);
			if (fwdWant != fwdD) {
				fwdEnv -= step;
				if (fwdEnv <= 0.f) {
					fwdEnv = 0.f;
					fwdD = fwdWant;
				}
			}
			else
				fwdEnv = std::min(1.f, fwdEnv + step);
			size_t fi = static_cast<size_t>((((w - 1 - fwdD) % size) + size) % size);
			fl = fwdEnv * buf[0][fi];
			fr = fwdEnv * buf[1][fi];
		}
		float fb = 0.8f * clampf(q[4], 0.f, 1.f);
		fbL = softLimit(fb * yl, 8.f);
		fbR = softLimit(fb * yr, 8.f);
		// MODE moves the dry and the reversed in 10 ms (no click when turned).
		static const float kDry[kRevModes] = {0.f, 1.f, 1.f, 0.f}, kRev[kRevModes] = {1.f, 0.8f, 1.f, 0.9f},
		                   kFwd[kRevModes] = {0.f, 0.f, 0.f, 1.f};
		if (!modeSet) {
			dryG = kDry[mode];
			revG = kRev[mode];
			fwdG = kFwd[mode];
			modeSet = true;
		}
		float c = modeCoef;
		dryG += (kDry[mode] - dryG) * c;
		revG += (kRev[mode] - revG) * c;
		fwdG += (kFwd[mode] - fwdG) * c;
		// (agent sons) REVERSE alone stands for the sound: the crescendo keeps
		// 1 / (2p + 1) of its power (-7.6 dB at the default); half of it given back.
		float rg = revG * (1.f + (onlyGain(fadeNow) - 1.f) * (1.f - dryG) * (1.f - fwdG));
		l = dekelKnee(dryG * dl + rg * yl + fwdG * fl);
		r = mono ? l : dekelKnee(dryG * dr + rg * yr + fwdG * fr);
	}
};

// --- GROWL -----------------------------------------------------------------------------------
constexpr const char* kLabelsGrowlRate[] = {"FOLLOW", "1/16", "1/8", "1/4", "1/2", "1 BAR"};
constexpr int kGrowlRates = 6;

/// A 2-pole state-variable filter (TPT), low and high pass at once, for
/// GROWL's crossover.
struct DekelSvf {
	float ic1 = 0.f, ic2 = 0.f, lo = 0.f, hi = 0.f;
	void step(float x, float g, float k) {
		float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		lo = v2;
		hi = x - k * v1 - v2;
	}
	void reset() { ic1 = ic2 = lo = hi = 0.f; }
};

struct Growl {
	/// (agent sons) Where the bass is split: under it the sound passes clean
	/// (SUB), over it the growl.
	static constexpr float kCross = 120.f;
	Fold fold;
	Vowel vowel;
	OnePole tone[2];
	DekelSvf cross[2][2], hp[2];
	float atTone = -1.f, sr = 48000.f, gCross = 0.f;
	void setSampleRate(float rate) {
		sr = rate;
		fold.setSampleRate(rate);
		vowel.setSampleRate(rate);
		gCross = std::tan(kPi * kCross / rate);
		msCoef = lagCoef(0.25f, rate);
		atTone = -1.f;
		reset();
	}
	void reset() {
		fold.reset();
		vowel.reset();
		for (int c = 0; c < 2; c++) {
			tone[c].reset();
			cross[c][0].reset();
			cross[c][1].reset();
			hp[c].reset();
		}
		msIn = msLo = msOut = 0.f;
	}
	/// (agent sons) The growl's level, whatever the sound and DRIVE: a sub
	/// sine leaves the formants little (the growl 30 dB under it at DRIVE 0),
	/// a saw a lot. Three slow levels (a quarter second): the sound's, its
	/// part under 120 Hz, the growl's. The growl takes the place of what is
	/// over 120 Hz (at least 0.45 of the sound: a sub still growls), x0.75 ..
	/// x1.25 with DRIVE, three quarters of the way, between x0.35 and x6.
	/// Slower than the vowel's LFO at 1/16 .. 1/2: its movement stays.
	float msIn = 0.f, msLo = 0.f, msOut = 0.f, msCoef = 0.f;
	static float share(float drive) { return 0.75f + 0.5f * clampf(drive, 0.f, 1.f); }
	float level(float drive) const {
		float over = std::max(msIn - msLo, 0.2f * msIn);
		float want = share(drive) * std::sqrt(over + 1e-6f), got = std::sqrt(msOut + 1e-6f);
		return clampf(std::pow(want / got, 0.75f), 0.35f, 6.f);
	}
	/// SUB: the sound under 120 Hz, 0 .. x2; at 50 % (the default) as it came in.
	static float subGain(float sub) { return 2.f * clampf(sub, 0.f, 1.f); }
	/// q: VOWEL, RATE, DEPTH, DRIVE, TONE, RESO, SUB.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		if (q[4] != atTone) {
			atTone = q[4];
			float hz = expMap(q[4], 400.f, 12000.f);
			tone[0].set(hz, sr);
			tone[1].set(hz, sr);
		}
		float dl = l, dr = mono ? l : r;
		// The drive: the house's sine folder, a little off centre (even harmonics).
		const float fq[5] = {0.85f * clampf(q[3], 0.f, 1.f), 0.6f, 0.f, 1.f, 0.55f};
		fold.process(l, r, fq, mono);
		// The vowels: the house's VOWEL, moved by the tempo or by the sound.
		int rate = pos(q[1], kGrowlRates);
		float depth = clampf(q[2], 0.f, 1.f);
		float vq[6] = {q[0], 0.5f, q[5], 0.f, 0.f, 0.5f};
		if (rate == 0)
			vq[5] = 0.5f + 0.5f * depth;
		else {
			vq[3] = static_cast<float>(rate - 1);  // 1/16 .. 1 BAR = the house's sync list 0..4
			vq[4] = depth;
		}
		vowel.process(l, r, vq, clock, mono);
		float s = subGain(q[6]), m = level(q[3]);
		const float kButter = 1.41421356f;
		float in2 = 0.f, lo2 = 0.f, out2 = 0.f;
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			float d = c ? dr : dl;
			// The bass under 120 Hz, two Butterworths (a Linkwitz-Riley crossover).
			cross[c][0].step(d, gCross, kButter);
			cross[c][1].step(cross[c][0].lo, gCross, kButter);
			float& y = c ? r : l;
			// The growl over it: what the folder left down there would fight the clean bass.
			hp[c].step(tone[c].lp(y), gCross, kButter);
			in2 += d * d;
			lo2 += cross[c][1].lo * cross[c][1].lo;
			out2 += hp[c].hi * hp[c].hi;
			// Its peaks (the formants ring) rounded from 4 V: the bass under it keeps its room.
			y = dekelKnee(softLimit(m * hp[c].hi, 4.f) + s * cross[c][1].lo);
		}
		msIn += (in2 - msIn) * msCoef;
		msOut += (out2 - msOut) * msCoef;
		msLo += (lo2 - msLo) * msCoef;
		if (mono)
			r = l;
	}
};

}  // namespace housefx
