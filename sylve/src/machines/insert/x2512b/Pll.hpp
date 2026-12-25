#pragma once
// (lot 2512b, effets) PLL: an oscillator that chases what plays, a multiple of it
// above, a division of it below, all three square; after the pedals built on the
// CD4046. PITCH moves the sound itself, and stays with it; here a machine listens
// and answers: right on a clean line, late and sliding with GLIDE, over the note
// and back with CHIRP, lost on a chord, which is what it is loved for.
//
// The chip's sheet and a pedal's manual (ref/moteurs/pll/SOURCES.md): one VCO, two
// phase comparators; a fuzz, a multiplier and a divider voice; the tracking on a
// knob. (est.): the loop as a spring that follows the period of the sound (its
// weight GLIDE, its damping CHIRP), a phase pulled to each period, the voices at
// the level of what comes in.
#include "../sons4/Kit4.hpp"

namespace ins27 {
using sons4::clamp01;
constexpr int kPllUps = 9, kPllDowns = 7;
constexpr const char* kLabelsPllUp[kPllUps] = {"OFF", "x1", "x2", "x3", "x4", "x5", "x6", "x8", "x1.5"};
constexpr float kPllUp[kPllUps] = {0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 8.f, 1.5f};
constexpr const char* kLabelsPllDown[kPllDowns] = {"OFF", "/2", "/3", "/4", "/5", "/6", "/8"};
constexpr float kPllDown[kPllDowns] = {0.f, 2.f, 3.f, 4.f, 5.f, 6.f, 8.f};

struct PllFx {
	float sr = 48000.f, lp1 = 0.f, lp2 = 0.f, dc = 0.f, top = 0.f, power = 0.f, amp = 0.f, prev = 0.f, u = 7.f, du = 0.f, aim = 7.f, nudge = 0.f, tone[2] = {}, hp[2] = {}, wUp = 0.f, wDown = 0.f, wFuzz = 0.f;
	float fuzzNow = -1.f, fuzzHeld = 0.f, wide = 0.f, widePrev = 0.f;
	double ph = 0.0;  // of the note, 0..240: every division and x1.5 come back to 0 there
	float since = 0.f, inc = 0.f;
	bool armed = false, high = false;
	int still = 0, count = 0;
	float listen = 0.f, spring = 1.f, damping = 1.f, tc = 1.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		listen = 1.f - std::exp(-6.2831853f * 260.f / sr);
		reset();
	}
	void reset() {
		lp1 = lp2 = dc = top = power = amp = prev = du = nudge = fuzzHeld = wide = widePrev = wUp = wDown = wFuzz = 0.f;
		tone[0] = tone[1] = hp[0] = hp[1] = 0.f;
		u = aim = 7.f;
		fuzzNow = -1.f;
		ph = 0.0;
		since = 1e6f;
		armed = high = false;
		still = count = 0;
	}
	static int latency() { return 0; }
	/// A square's two edges with no step sharper than a sample's (d: turns a sample).
	static float square(float p, float d) {
		auto blep = [&](float x) {
			if (x < d) {
				x /= d;
				return x + x - x * x - 1.f;
			}
			if (x > 1.f - d) {
				x = (x - 1.f) / d;
				return x * x + x + x + 1.f;
			}
			return 0.f;
		};
		float h = p + 0.5f;
		h -= h >= 1.f ? 1.f : 0.f;
		return (p < 0.5f ? 1.f : -1.f) + blep(p) - blep(h);
	}
	/// q: UP, DOWN, GLIDE, CHIRP, FUZZ, DOWN LVL, TONE.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		const float x = 0.5f * (l + r);
		auto lagOf = [&](float hz) { return 6.2831853f * hz / sr; };
		dc += lagOf(25.f) * (x - dc);
		// What it listens to: the bottom of the sound, where the note is.
		lp1 += listen * (x - dc - lp1);
		lp2 += listen * (lp1 - lp2);
		const float a = std::fabs(lp2);
		top = a > top ? top + (a - top) * std::min(1.f, lagOf(300.f)) : top * (1.f - lagOf(2.5f));
		power += lagOf(x * x > power ? 60.f : 6.f) * (x * x - power);
		const bool on = power > 1e-5f;
		amp += lagOf(200.f) * ((on ? std::sqrt(power) : 0.f) - amp);
		since += 1.f;
		if (lp2 < -0.25f * top)
			armed = true;
		if (armed && prev <= 0.f && lp2 > 0.f && on) {
			armed = false;
			const float late = lp2 / (lp2 - prev), len = since - late;
			if (len > sr / 2500.f && len < sr / 22.f) {
				aim = std::log2(sr / len);
				if (still == 0) {  // the first note it hears: there at once
					u = aim;
					du = 0.f;
				}
				still = 1;
				// The phase of the note is 0 here: pulled there over the next periods.
				float e = static_cast<float>(ph - std::floor(ph)) - late * inc;
				e -= std::floor(e + 0.5f);
				nudge = -0.12f * e;
			}
			since = late;
		}
		prev = lp2;
		if (since > 0.25f * sr)
			nudge = 0.f;
		// A weight on a spring, pulled to the note.
		if ((count++ & 15) == 0) {
			spring = 6.2831853f * 70.f * std::exp2(-7.2f * clamp01(q[2]));
			damping = std::exp2(-4.2f * clamp01(q[3]));
			tc = 1.f - std::exp(-6.2831853f * std::min(sons4::expMap(q[6], 300.f, 16000.f), 0.45f * sr) / sr);
		}
		du += (spring * spring * (aim - u) - 2.f * damping * spring * du) / sr;
		u = std::min(11.5f, std::max(3.5f, u + du / sr));
		inc = std::exp2(u) / sr * (1.f + nudge);
		ph += static_cast<double>(inc);
		if (ph >= 240.0)
			ph -= 240.0;
		const int up = sons4::pos(q[0], kPllUps), down = sons4::pos(q[1], kPllDowns);
		const float k = lagOf(30.f);
		wUp += k * ((up ? 1.f : 0.f) - wUp);
		wDown += k * ((down ? 1.3f * clamp01(q[5]) : 0.f) - wDown);
		wFuzz += k * (1.3f * clamp01(q[4]) - wFuzz);
		auto voice = [&](float by) {
			const double t = ph * static_cast<double>(by);
			return square(static_cast<float>(t - std::floor(t)), std::min(0.45f, inc * by));
		};
		const float hi = up ? voice(kPllUp[up]) : 0.f, lo = down ? voice(1.f / kPllDown[down]) : 0.f;
		// The fuzz: the sound itself made square, a sample late for its edge.
		wide = x - dc;
		const float h = 0.08f * amp;
		float cut = 0.f, next = 0.f;
		if (high ? wide < -h : wide > h) {
			const float from = high ? -h : h, t = std::min(1.f, std::max(0.f, (wide - from) / (wide - widePrev + (wide > widePrev ? 1e-9f : -1e-9f))));
			const float s = high ? -1.f : 1.f;  // the edge was t samples ago
			high = !high;
			cut = s * t * t;
			next = -s * (1.f - t) * (1.f - t);
		}
		widePrev = wide;
		const float fz = fuzzHeld + cut;
		fuzzHeld = (high ? 1.f : -1.f) + next;
		const float all = std::sqrt(0.15f + wUp * wUp + wDown * wDown + wFuzz * wFuzz);
		const float mid = amp / all;
		// UP leans left, DOWN stays in the middle.
		float y[2] = {mid * (1.12f * wUp * hi + wDown * lo + 0.88f * wFuzz * fz), mid * (0.88f * wUp * hi + wDown * lo + 1.12f * wFuzz * fz)};
		for (int c = 0; c < 2; c++) {
			tone[c] += tc * (y[c] - tone[c]);
			hp[c] += lagOf(15.f) * (tone[c] - hp[c]);
			y[c] = tone[c] - hp[c];
		}
		if (amp < 1e-4f && !on)
			still = 0;
		l = y[0];
		r = mono ? y[0] : y[1];
	}
};

}  // namespace ins27
