#pragma once
// (2026-12-25, moteurs 5) STYLO: the Dubreq Stylophone (1968). Documented
// (ref/moteurs/stylophone/SOURCES.md): a unijunction transistor as a relaxation oscillator (a
// capacitor that fills by an exponential and empties at once: a buzz, not a square), a wire that
// closes the circuit on a printed plate (its scratch, and every plate it crosses on the way), a
// phase-shift vibrato near 7 Hz that takes half a second to start, a dull line out; the 350S adds
// an octave under and a wah moved by a light cell. Est.: how curved the ramp is, the time a plate
// takes, the bounces, the wah's travel.
#include "Common.hpp"

namespace rare {

struct Stylus {
	enum { BUZZ, TONE, SLIDE, SCRATCH, WOBBLE, WAH, SUB };
	float ph = 0.f, inc = 0.005f, k = 2.f, norm = 1.f, mean = 0.f, sub = 0.f, gone = 0.f, sr = 48000.f, plate = 0.f, left = 0.f, contact = 1.f, lift = 0.f, scratch = 0.f, rub = 0.f, wobble = 0.f, vibPh = 0.f, wah = 0.f;
	bool first = true, up = false;
	core::mot::Edge edge;
	core::mot::Svf res;
	float g = 0.1f;
	Pole dull;
	Noise n;
	void reset() {
		ph = 0.f;
		first = true;
		gone = vibPh = 0.f;
		contact = 0.f, lift = 1.f, bite = 1.f;
		plate = left = 0.f;
		edge.reset();
		res.reset();
		dull.y = 0.f;
	}
	void slow(const In& in) {
		sr = in.sr;
		const float dt = 16.f / sr;
		if (first) {  // the wire leaves the last plate and crosses the others
			first = false;
			left = clamp(static_cast<float>(in.from - in.key), -24.f, 24.f) * (in.q[SLIDE] > 0.004f ? 1.f : 0.f);
			n.s ^= static_cast<uint32_t>(in.key * 7919 + 1);
			if (!n.s)
				n.s = 1;
		}
		gone += dt;
		const float each = 0.004f + 0.09f * in.q[SLIDE] * in.q[SLIDE];  // seconds a plate
		if (left != 0.f) {
			plate += dt;
			if (plate >= each) {
				plate -= each;
				left += left > 0.f ? -1.f : 1.f;
				if (std::fabs(left) < 0.5f)
					left = 0.f;
				lift = 1.f;  // between two plates the circuit is open
			}
		}
		vibPh += 7.f * dt;
		vibPh -= std::floor(vibPh);
		wobble = 0.45f * in.q[WOBBLE] * in.q[WOBBLE] * clamp01(2.f * gone - 0.2f);
		inc = clamp(in.inc * core::mot::exp2((left + wobble * sine(vibPh)) / 12.f), 0.f, 0.4f);
		// the capacitor: from a straight ramp to one that rises at once and waits
		k = 0.4f + 7.f * in.q[BUZZ];
		const float e = std::exp(-k);
		norm = 1.f / (1.f - e);
		mean = norm * (1.f - (1.f - e) / k);
		sub = in.q[SUB];
		scratch = in.q[SCRATCH];
		rub = 2.f * 14.f * scratch * scratch / sr;  // up to 14 times a second (est.)
		dull.set(500.f * core::mot::exp2(4.4f * in.q[TONE]), sr);
		wah = in.q[WAH];
		g = core::mot::warp(600.f * core::mot::exp2(1.6f * (sine(1.6f * gone) + in.lfo)), sr);
	}
	float ramp(float x) const { return norm * (1.f - core::mot::exp2(-1.442695f * k * x)) - mean; }
	float next() {
		ph += inc;
		if (ph >= 1.f) {
			ph -= 1.f;
			edge.step(-1.f, ph / inc);
			up = !up;
			edge.step(up ? 0.8f * sub : -0.8f * sub, ph / inc);
		}
		float y = 1.7f * edge.out(ramp(ph) + sub * (up ? 0.4f : -0.4f));
		// the wire: it opens and closes a few times as it lands
		lift -= lift > 0.f ? 90.f / sr : 0.f;
		const float r = n.next();
		if (r > 1.f - rub)  // a worn plate: the wire leaves it a moment while it rubs
			lift = 0.5f + 0.5f * scratch;
		if (lift > 0.f) {
			if (r > 1.f - 0.16f * lift)
				contact = contact > 0.5f ? 1.f - scratch : 1.f;
			y += 1.3f * scratch * lift * n.next();
		}
		else
			contact = 1.f;
		bite += 0.35f * (contact - bite);
		y = dull.lp(y * bite);
		if (wah > 0.001f) {
			res.step(y, g, 0.22f);
			y += wah * (1.5f * res.bp - 0.75f * y);
		}
		return y;
	}
	float bite = 1.f;
};

}  // namespace rare
