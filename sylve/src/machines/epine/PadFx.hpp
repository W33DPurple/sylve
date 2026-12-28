#pragma once
// ÉPINE (lot 16): the effect of a pad, its own, in its voice. Small on purpose: it starts with
// the first sample of the sound (an insert of core/Insert.hpp warms up for 20 ms, then fades in:
// the attack of a zap would be gone), its tail rings on after the sound, and a pad struck again
// finds its tail where it left it. Two settings each, named after what they do.
//
//   DISPERSE  the lows arrive late: a click becomes a laser (J. O. Smith's all-pass chains)
//   COMB      a string tuned on the pad's own note, a few semitones off if wanted
//   FLANGE    the sound against itself, a hair later, left and right apart
//   PHASER    eight all-passes, notches that slide
//   SHIFT     every partial moved by the same hertz (house/Common.hpp's Hilbert), round again
//   RING      times a sine: robots, metal
//   FOLD      the wave folded back on itself (four times oversampled)
//   STUTTER   its first slice, again and again, higher or softer each time
//   ECHO      its own, on the tempo, from side to side
//   ROOM      a small dense room of its own
//   VOWEL     a mouth: A E I O U, a child's or a giant's
//
// Pure C++17; the lines are made by setSampleRate(), nothing is allocated while a sample is
// processed. Units: 1 = 5 V, as the voice.
#include "../insert/house/Common.hpp"
#include "../orage/Risers2.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace epine {

/// The vowels (F1, F2, F3 in Hz), A E I O U: VOX's, ALIEN's, the VOWEL effect's.
constexpr float kVowel[5][3] = {{800.f, 1150.f, 2900.f}, {400.f, 2000.f, 2600.f}, {300.f, 2300.f, 3000.f}, {450.f, 800.f, 2830.f}, {325.f, 700.f, 2530.f}};

enum PadFxKind { PX_OFF, PX_DISPERSE, PX_COMB, PX_FLANGE, PX_PHASER, PX_SHIFT, PX_RING, PX_FOLD, PX_STUTTER, PX_ECHO, PX_ROOM, PX_VOWEL, PX_COUNT };
constexpr const char* kPadFxNames = "OFF|DISPERSE|COMB|FLANGE|PHASER|SHIFT|RING|FOLD|STUTTER|ECHO|ROOM|VOWEL";
/// What its two settings are.
constexpr const char* kPadFxKnobs[PX_COUNT][2] = {{"--", "--"},     {"Freq", "Amount"}, {"Tune", "Ring"}, {"Place", "Feedback"}, {"Place", "Feedback"}, {"Shift", "Feedback"},
                                                  {"Freq", "Depth"}, {"Fold", "Bias"},   {"Slice", "Change"}, {"Time", "Feedback"},  {"Size", "Decay"},     {"Vowel", "Mouth"}};
constexpr const char* kPadEchoNames = "1/64|1/32|1/16T|1/16|1/8T|1/8|1/8D|1/4";
constexpr float kPadEchoBeats[8] = {1.f / 16.f, 0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f};
constexpr const char* kPadSliceNames = "1/8|1/16|1/16T|1/32|1/32T|1/64|1/64T|1/128";
constexpr float kPadSliceBeats[8] = {0.5f, 0.25f, 1.f / 6.f, 0.125f, 1.f / 12.f, 1.f / 16.f, 1.f / 24.f, 1.f / 32.f};
inline float fx01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline int fxEighth(float v) { return static_cast<int>(std::lround(7.f * fx01(v))); }
inline int fxCombTune(float v) { return static_cast<int>(std::lround(48.f * fx01(v) - 24.f)); }
inline float fxShiftHz(float v) {
	const float b = 2.f * fx01(v) - 1.f;
	return (b < 0.f ? -2500.f : 2500.f) * std::fabs(b * b * b);
}
/// Setting `i` (0, 1) of effect `kind`, in words.
inline void padFxText(int kind, int i, float v, char* out, size_t size) {
	auto pick = [&](const char* list, int k) {
		const char* p = list;
		while (k > 0 && *p)
			if (*p++ == '|')
				k--;
		size_t n = 0;
		while (p[n] && p[n] != '|')
			n++;
		std::snprintf(out, size, "%.*s", static_cast<int>(n), p);
	};
	auto hertz = [&](float hz) { std::snprintf(out, size, std::fabs(hz) < 1000.f ? "%.0fHz" : "%.1fkHz", static_cast<double>(std::fabs(hz) < 1000.f ? hz : 0.001f * hz)); };
	if (kind <= PX_OFF || kind >= PX_COUNT)
		std::snprintf(out, size, "--");
	else if (kind == PX_DISPERSE && i == 0)
		hertz(housefx::expMap(v, 60.f, 9000.f));
	else if (kind == PX_COMB && i == 0)
		std::snprintf(out, size, "%+dst", fxCombTune(v));
	else if (kind == PX_SHIFT && i == 0)
		hertz(fxShiftHz(v));
	else if (kind == PX_RING && i == 0)
		hertz(housefx::expMap(v, 15.f, 6000.f));
	else if (kind == PX_STUTTER)
		i == 0 ? pick(kPadSliceNames, fxEighth(v)) : (void) std::snprintf(out, size, std::fabs(v - 0.5f) < 0.01f ? "same" : v < 0.5f ? "soft %d" : "high %d", static_cast<int>(std::lround(200.f * std::fabs(v - 0.5f))));
	else if (kind == PX_ECHO && i == 0)
		pick(kPadEchoNames, fxEighth(v));
	else if (kind == PX_VOWEL && i == 0)
		pick("A|A-E|E|E-I|I|I-O|O|O-U|U", static_cast<int>(std::lround(8.f * fx01(v))));
	else if (kind == PX_VOWEL)
		std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(200.f * (v - 0.5f))));
	else
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(100.f * v)));
}

struct PadFx {
	/// A line that knows how much of it is new: struck from rest it reads silence, with nothing to clear.
	struct Ring {
		std::vector<float> b;
		int mask = 0, w = 0, fresh = 0;
		void make(int least) {
			int n = 1;
			while (n < least + 8)
				n <<= 1;
			b.assign(static_cast<size_t>(n), 0.f);
			mask = n - 1;
			w = fresh = 0;
		}
		void rest() { fresh = 0; }
		void push(float x) {
			b[static_cast<size_t>(w)] = x;
			w = (w + 1) & mask;
			if (fresh <= mask)
				fresh++;
		}
		float at(int d) const { return d <= fresh && d >= 1 ? b[static_cast<size_t>((w - d) & mask)] : 0.f; }
		float tap(float d) const {
			const float lim = static_cast<float>(mask - 2);
			d = d < 1.f ? 1.f : (d > lim ? lim : d);
			const int i = static_cast<int>(d);
			const float f = d - static_cast<float>(i), a = at(i);
			return a + (at(i + 1) - a) * f;
		}
	};
	/// No DC in a loop: a comb, a flanger and all-passes pass it round, louder each time.
	struct NoDc {
		float x = 0.f, y = 0.f;
		float next(float in, float r) {
			y = in - x + r * y;
			x = in;
			return y;
		}
	};
	NoDc nodc[2];
	float dcR = 0.997f;
	static constexpr int kStages = 40, kPhase = 8;
	float sr = 48000.f, dt = 1.f / 48000.f;
	int kind = PX_OFF;
	Ring line[2];              // COMB, FLANGE, SHIFT, STUTTER, ECHO
	Ring room[4], pre[2];      // ROOM
	float in = 1.f;            // the wet that comes in, 5 ms, when the effect is changed under a sound
	float hot = 0.f;           // how loud what comes out is: the tail is over when it is quiet
	int still = 0;             // samples it has been quiet
	// at the control points
	float c1 = 0.f, c2 = 0.f, d1 = 0.f, d2 = 0.f;
	int stages = 0;
	float time = 0.f, timeTo = 0.f, fb = 0.f, fbTo = 0.f, amt = 0.f, amtTo = 0.f, bias = 0.f;
	float ph = 0.f, ph2 = 0.f, inc = 0.f;
	float z1[kStages] = {}, z2[kStages] = {};
	float apL[kPhase] = {}, apR[kPhase] = {}, fbL = 0.f, fbR = 0.f, damp = 0.f, dampR = 0.f, was = 0.f;
	float lp[4] = {};
	housefx::Hilbert hil;
	orage::Svf f[3];
	// STUTTER
	int slice = 0, seen = 0, turn = 0;
	double head = 0.0;
	float change = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dt = 1.f / sr;
		dcR = 1.f - 6.2831853f * 20.f * dt;
		for (Ring& r : line)
			r.make(static_cast<int>(0.72f * sr));
		for (Ring& r : room)
			r.make(static_cast<int>(0.075f * sr));
		for (Ring& r : pre)
			r.make(static_cast<int>(0.012f * sr));
		rest();
	}
	void rest() {
		for (Ring& r : line)
			r.rest();
		for (Ring& r : room)
			r.rest();
		for (Ring& r : pre)
			r.rest();
		for (int i = 0; i < kStages; i++)
			z1[i] = z2[i] = 0.f;
		for (int i = 0; i < kPhase; i++)
			apL[i] = apR[i] = 0.f;
		for (float& x : lp)
			x = 0.f;
		for (orage::Svf& s : f)
			s.reset();
		hil.reset();
		fbL = fbR = damp = dampR = was = hot = 0.f;
		nodc[0] = nodc[1] = NoDc();
		ph = ph2 = 0.f;
		still = stages = 0;
		time = -1.f;  // the settings are taken at once
	}
	/// A strike with effect `k`; `same`: its pad again, its tail stays.
	void strike(int k, bool same) {
		if (k != kind || !same) {
			rest();
			in = 1.f;
		}
		kind = k;
		seen = turn = 0;
		head = 0.0;
		still = 0;
		if (k == PX_STUTTER)
			line[0].rest();
	}
	/// What rings in it, softer: a tail struck again while it was fading out goes on from there.
	void soften(float g) {
		auto all = [g](Ring* r, int n) {
			for (int i = 0; i < n; i++)
				for (float& x : r[i].b)
					x *= g;
		};
		all(line, 2), all(room, 4), all(pre, 2);
		for (float& x : z1) x *= g;
		for (float& x : z2) x *= g;
		for (float& x : lp) x *= g;
		damp *= g, dampR *= g;
		for (NoDc& d : nodc) d.x *= g, d.y *= g;
	}
	bool tails() const { return kind == PX_DISPERSE || kind == PX_COMB || kind == PX_FLANGE || kind == PX_SHIFT || kind == PX_ECHO || kind == PX_ROOM; }
	/// Still heard after the sound?
	bool ringing() const { return tails() && still < static_cast<int>((kind == PX_ECHO ? 0.75f : 0.06f) * sr); }

	/// At the control points: the effect, its two settings (0..1), the pad's note, the tempo.
	void control(int k, float a, float b, float hz, float bpm) {
		if (k != kind) {
			rest();
			kind = k;
			in = 0.f;
			seen = turn = 0;
			head = 0.0;
		}
		const bool first = time < 0.f;
		const float beat = 60.f / (bpm > 20.f ? bpm : 120.f) * sr;
		switch (kind) {
			case PX_DISPERSE: {
				const float w = 6.2831853f * housefx::clampf(housefx::expMap(a, 60.f, 9000.f), 20.f, 0.44f * sr) * dt;
				const float al = std::sin(w) / 2.4f, a0 = 1.f / (1.f + al);
				c1 = -2.f * std::cos(w) * a0;
				c2 = (1.f - al) * a0;
				const int want = static_cast<int>(std::lround(kStages * std::pow(fx01(b), 1.3f)));
				for (int i = stages; i < want; i++)
					z1[i] = z2[i] = 0.f;
				stages = want;
				timeTo = 1.f;
				break;
			}
			case PX_COMB: {
				timeTo = sr / housefx::clampf(hz * std::exp2(static_cast<float>(fxCombTune(a)) / 12.f), 25.f, 0.2f * sr);
				fbTo = std::exp(-6.9078f * timeTo * dt / (0.03f * std::pow(130.f, fx01(b))));  // -60 dB in 30 ms .. 4 s
				break;
			}
			case PX_FLANGE:
				timeTo = 0.0002f * sr * std::pow(45.f, fx01(a));  // 0.2 .. 9 ms
				fbTo = 0.94f * (2.f * fx01(b) - 1.f);
				inc = 0.35f * dt;
				break;
			case PX_PHASER:
				timeTo = 1.f;
				d1 = housefx::expMap(a, 120.f, 6000.f);
				fbTo = 0.88f * fx01(b);
				ph += 0.4f * 8.f * dt;
				ph -= std::floor(ph);
				{
					const float sweep = 0.7f * std::sin(6.2831853f * ph);
					auto coef = [&](float at) {
						const float t = std::tan(3.14159265f * housefx::clampf(at, 20.f, 0.45f * sr) * dt);
						return (t - 1.f) / (t + 1.f);
					};
					c1 = coef(d1 * std::exp2(sweep));
					c2 = coef(d1 * std::exp2(0.35f - sweep));
				}
				break;
			case PX_SHIFT:
				inc = fxShiftHz(a) * dt;
				fbTo = 0.9f * fx01(b);
				timeTo = 0.018f * sr;
				break;
			case PX_RING:
				inc = housefx::expMap(a, 15.f, 6000.f) * dt;
				amtTo = fx01(b);
				timeTo = 1.f;
				break;
			case PX_FOLD:
				amtTo = 1.f + 11.f * fx01(a) * fx01(a);
				bias = 1.4f * fx01(b);
				timeTo = 1.f;
				break;
			case PX_STUTTER:
				if (seen == 0)
					slice = static_cast<int>(housefx::clampf(kPadSliceBeats[fxEighth(a)] * beat, 0.004f * sr, 0.7f * sr));
				change = 2.f * fx01(b) - 1.f;
				timeTo = 1.f;
				break;
			case PX_ECHO:
				timeTo = housefx::clampf(kPadEchoBeats[fxEighth(a)] * beat, 0.002f * sr, 0.7f * sr);
				fbTo = 0.93f * fx01(b);
				break;
			case PX_ROOM:
				timeTo = 0.25f + 0.75f * fx01(a);
				fbTo = std::exp(-6.9078f * 0.061f * timeTo / (0.08f * std::pow(40.f, fx01(b))));  // -60 dB in 80 ms .. 3 s
				break;
			case PX_VOWEL: {
				const float v = 4.f * fx01(a), size = std::exp2(1.6f * (fx01(b) - 0.5f));
				const int i = v >= 4.f ? 3 : static_cast<int>(v);
				for (int n = 0; n < 3; n++)
					f[n].set(size * (kVowel[i][n] + (kVowel[i + 1][n] - kVowel[i][n]) * (v - static_cast<float>(i))), n == 2 ? 11.f : 8.f, sr);
				timeTo = 1.f;
				break;
			}
			default: break;
		}
		if (first)
			time = timeTo, fb = fbTo, amt = amtTo;
	}

	/// Untouched to 4.5 V, 6.2 V at most: an echo on its echo, a resonance on its note.
	static float under(float v) {
		const float over = std::fabs(v) - 0.9f;
		if (over <= 0.f)
			return v;
		const float m = 0.9f + 0.34f * over / (0.34f + over);
		return v < 0.f ? -m : m;
	}
	/// One sample: `y` the sound (mono), `side` its width; `mix` 0..1. ECHO and ROOM are heard beside the sound.
	void process(float& y, float& side, float mix) {
		if (kind == PX_OFF)
			return;
		const float glide = kind == PX_ECHO || kind == PX_ROOM ? 0.0006f : 0.01f;
		time += (timeTo - time) * glide;
		fb += (fbTo - fb) * 0.01f;
		amt += (amtTo - amt) * 0.01f;
		const float x = y;
		float w = x, ws = 0.f;
		switch (kind) {
			case PX_DISPERSE:
				for (int i = 0; i < stages; i++) {
					const float o = c2 * w + z1[i];
					z1[i] = c1 * (w - o) + z2[i];
					z2[i] = w - c2 * o;
					w = o;
				}
				w *= 1.f - 0.3f * static_cast<float>(stages) / kStages;  // spread in time, its peaks add
				break;
			case PX_COMB: {
				const float o = line[0].tap(time);
				damp += (o - damp) * 0.6f;
				w = housefx::softLimit(x * std::sqrt(1.f - 0.95f * fb) + nodc[0].next(fb * damp, dcR), 1.6f);  // a long ring is no louder
				line[0].push(w);
				break;
			}
			case PX_FLANGE: {
				ph += inc;
				ph -= std::floor(ph);
				const float m = 0.35f * orage::fastSin01(ph);
				const float l = line[0].tap(time * (1.f + m)), r = line[0].tap(time * (1.15f - m));
				line[0].push(housefx::softLimit(x + nodc[0].next(fb * 0.5f * (l + r), dcR), 1.6f));
				w = 0.52f * (x + 0.5f * (l + r));
				ws = 0.26f * (l - r);
				break;
			}
			case PX_PHASER: {
				float l = x + fb * fbL, r = x + fb * fbR;
				for (int i = 0; i < kPhase; i++) {  // first-order all-passes
					const float ol = c1 * l + apL[i], orr = c2 * r + apR[i];
					apL[i] = l - c1 * ol;
					apR[i] = r - c2 * orr;
					l = ol, r = orr;
				}
				fbL = housefx::softLimit(nodc[0].next(l, dcR), 1.6f), fbR = housefx::softLimit(nodc[1].next(r, dcR), 1.6f);
				w = (0.5f - 0.14f * fb) * (x + 0.5f * (l + r));
				ws = (0.25f - 0.07f * fb) * (l - r);
				break;
			}
			case PX_SHIFT: {
				float re, im;
				hil.process(x + fb * line[0].tap(time), re, im);
				ph += inc;
				ph -= std::floor(ph);
				const float c = std::cos(6.2831853f * ph), s = std::sin(6.2831853f * ph);
				w = re * c + im * s;
				line[0].push(housefx::softLimit(nodc[0].next(w, dcR), 1.6f));
				w *= 0.65f;
				break;
			}
			case PX_RING: {
				ph += inc;
				ph -= std::floor(ph);
				const float c = orage::fastSin01(ph);
				w = x * (1.f - amt + amt * 1.4f * c);
				break;
			}
			case PX_FOLD: {
				float sum = 0.f;
				for (int i = 1; i <= 4; i++)  // four points between the last sample and this one
					sum += std::sin(amt * (was + (x - was) * 0.25f * static_cast<float>(i)) + bias);
				was = x;
				w = nodc[0].next(0.8f * (0.25f * sum - std::sin(bias)), dcR);
				break;
			}
			case PX_STUTTER: {
				if (seen < slice) {  // the first slice: heard as it is, and kept
					line[0].push(x);
					const int left = slice - seen, edge = static_cast<int>(0.001f * sr) + 1;
					w = left < edge ? x * static_cast<float>(left) / static_cast<float>(edge) : x;
					seen++;
					break;
				}
				const float step = change > 0.f ? std::exp2(std::fmin(4.f, static_cast<float>(turn + 1) * change * 0.5f)) : 1.f;  // four octaves up at most
				const float soft = change < 0.f ? std::pow(1.f + 0.75f * change, static_cast<float>(turn + 1)) : 1.f;
				const float pos = static_cast<float>(head);
				w = line[0].tap(static_cast<float>(slice) - pos) * soft;
				const float edge = 0.001f * sr, near = std::fmin(pos, static_cast<float>(slice) - pos);
				if (near < edge)
					w *= near / edge;
				head += step;
				if (head >= slice) {
					head = std::fmod(head, static_cast<double>(slice));
					if (turn < 48)
						turn++;
				}
				break;
			}
			case PX_ECHO: {
				const float l = line[0].tap(time), r = line[1].tap(time);
				damp += (l - damp) * 0.45f;
				dampR += (r - dampR) * 0.45f;
				line[0].push(x + fb * dampR);  // from side to side
				line[1].push(fb * damp);
				w = 0.5f * (l + r);
				ws = 0.5f * (l - r);
				break;
			}
			case PX_ROOM: {
				float d = x;
				static constexpr float kPre[2] = {0.0047f, 0.0083f}, kMs[4] = {0.0297f, 0.0371f, 0.0411f, 0.0437f};
				for (int i = 0; i < 2; i++) {  // the grain of the walls
					const float o = pre[i].at(static_cast<int>(kPre[i] * sr) + 1);
					const float v = d - 0.6f * o;
					pre[i].push(v);
					d = o + 0.6f * v;
				}
				float o[4], sum = 0.f;
				for (int i = 0; i < 4; i++) {
					o[i] = room[i].tap(kMs[i] * sr * time * 1.6f);
					lp[i] += (o[i] - lp[i]) * 0.55f;
					sum += lp[i];
				}
				for (int i = 0; i < 4; i++)
					room[i].push(0.5f * d + fb * (lp[i] - 0.5f * sum));
				w = 0.24f * (o[0] + o[1] + o[2] + o[3]);
				ws = 0.24f * (o[0] - o[1] + o[2] - o[3]);
				break;
			}
			case PX_VOWEL:
				for (orage::Svf& s : f)
					s.process(x);
				w = 0.38f * (f[0].bp + 0.6f * f[1].bp + 0.3f * f[2].bp);
				break;
			default: break;
		}
		if (!std::isfinite(w) || !std::isfinite(ws)) {
			rest();
			w = ws = 0.f;
		}
		const float h = std::fabs(w) + std::fabs(ws);
		hot += (h > hot ? 1.f : 0.0004f) * (h - hot);
		still = hot * mix < 1e-4f ? still + 1 : 0;
		if (in < 1.f)
			in = std::fmin(1.f, in + dt / 0.005f);
		const float m = mix * in;
		y = kind == PX_ECHO || kind == PX_ROOM ? x + m * w : x + (w - x) * m;
		if (m > 0.f)
			y = under(y);
		side = side * (kind == PX_ECHO || kind == PX_ROOM ? 1.f : 1.f - m) + m * ws;
	}
};

}  // namespace epine
