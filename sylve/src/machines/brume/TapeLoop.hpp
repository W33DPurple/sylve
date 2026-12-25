#pragma once
// BRUME's tape loop: a loop of tape that the drone is recorded onto and that
// wears a little at every pass. Written here (the RE-201 has no loop to play
// back), with the RE-201 replica's motor for the wow and the flutter
// (spaceecho/Tape.hpp, re201::Transport, used as it is) and its tape
// saturation law (a tanh, re201::softClip).
//
//   - the write head records, at every sample, what the layer is fed (FEED of
//     the layer: the mix of the other layers, one of them, or the absorbed
//     input) over what the tape already held, read at the same place: a
//     sound-on-sound loop;
//   - what the tape held loses a little at each pass: its level (DEGRADE),
//     its treble (a low-pass that closes with DEGRADE), it saturates
//     (SATURATE), hiss is added (HISS) and short drops of level pass now and
//     then (DROPOUT): Basinski's disintegration loop, slowly;
//   - the play heads: one per note of the column. The root row reads the loop
//     at its speed; the other rows read it faster or slower by the ratio of
//     their interval (the fifth 3:2 in partials, 2^(7/12) in scale mode), so
//     the pads transpose what the tape holds. WOW drives the motor's wow and
//     flutter, on every head;
//   - Record (the Push button) is a capture pass: one whole loop where the
//     tape takes the input alone, replacing what it held.
//   - (2026-11-05, son) A head that reads faster than the tape was written
//     (a pad above the root) would fold back what it pushes past Nyquist: the
//     write head also keeps a copy of the tape filtered at half its band
//     (`half`, a centred FIR a few samples behind it), and a fast head reads
//     that copy, crossfaded with the tape in octaves up to an octave above
//     (Core's "Analog character"; off: the tape alone, as before).
// Nothing is allocated after setSampleRate().
#include "../orage/spaceecho/Tape.hpp"
#include "../orage/spaceecho/SpaceEcho.hpp"
#include "Natives.hpp"
#include "../../core/Analog.hpp"

#include <cmath>
#include <vector>

namespace brume {

struct TapeLoop {
	static constexpr float kMaxSeconds = 24.f;
	std::vector<float> buf;  // L R interleaved
	std::vector<float> half; // the same, filtered at half its band (kHalfSide samples behind the write head)
	static constexpr int kHalfSide = 7;
	float halfTap[2 * kHalfSide + 1] = {};
	int capacity = 0;
	float sr = 48000.f;
	int len = 48000;
	int w = 0;
	double head[kRows] = {};
	bool headOn[kRows] = {};
	re201::Transport motor;
	float lpL = 0.f, lpR = 0.f;
	uint32_t rng = 0x5EED1234u;
	float drop = 1.f, dropTarget = 1.f;
	int dropLeft = 0;
	bool capturing = false;
	int captureLeft = 0;
	float level = 0.f;  // what the loop holds, for the display (rms)
	float lastDegrade = -1.f, cutK = 0.f, dropK = 0.f;

	void setSampleRate(float rate) {
		sr = rate;
		capacity = static_cast<int>(kMaxSeconds * rate) + 4;
		buf.assign(static_cast<size_t>(capacity) * 2, 0.f);
		half.assign(static_cast<size_t>(capacity) * 2, 0.f);
		// A half-band low pass, Blackman window, unity at DC.
		float sum = 0.f;
		for (int k = -kHalfSide; k <= kHalfSide; k++) {
			double x = 0.5 * k, s = k == 0 ? 1.0 : std::sin(3.14159265358979 * x) / (3.14159265358979 * x);
			double wn = 0.42 + 0.5 * std::cos(3.14159265358979 * k / (kHalfSide + 1)) + 0.08 * std::cos(2.0 * 3.14159265358979 * k / (kHalfSide + 1));
			halfTap[k + kHalfSide] = static_cast<float>(s * wn);
			sum += halfTap[k + kHalfSide];
		}
		for (float& t : halfTap)
			t /= sum;
		motor.setSampleRate(rate);
		dropK = 1.f - std::exp(-1.f / (0.02f * rate));
		lastDegrade = -1.f;
		w = 0;
		len = std::min(capacity - 4, static_cast<int>(rate * 11.f));
	}
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
		std::fill(half.begin(), half.end(), 0.f);
		capturing = false;
	}
	float noise() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (2.f / 16777216.f) - 1.f;
	}
	void startCapture() {
		capturing = true;
		captureLeft = len;
	}
	float captureProgress() const { return capturing && len > 0 ? 1.f - static_cast<float>(captureLeft) / len : 0.f; }

	float read(double pos, int c) const { return readFrom(buf, pos, c); }
	float readFrom(const std::vector<float>& tape, double pos, int c) const {
		int i0 = static_cast<int>(pos);
		float t = static_cast<float>(pos - i0);
		auto at = [&](int i) {
			i = i % len;
			if (i < 0)
				i += len;
			return tape[static_cast<size_t>(i) * 2 + c];
		};
		float xm = at(i0 - 1), x0 = at(i0), x1 = at(i0 + 1), x2 = at(i0 + 2);
		float c1 = 0.5f * (x1 - xm);
		float c2 = xm - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
		float c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
		return ((c3 * t + c2) * t + c1) * t + x0;
	}

	/// One sample. `ratio[v]` and `amp[v]`: the heads (0 = not playing).
	void process(float inL, float inR, float feed, const float* native, const float* ratio, const float* amp, float timbre,
	             float position, float& outL, float& outR) {
		if (capacity <= 0)
			return;
		int want = static_cast<int>(std::lround(clampN(native[TP_LENGTH], 1.f, kMaxSeconds) * sr));
		want = want < 64 ? 64 : (want > capacity - 4 ? capacity - 4 : want);
		if (want != len) {
			len = want;
			if (w >= len)
				w %= len;
		}
		float degrade = clampN(native[TP_DEGRADE], 0.f, 1.f);
		float sat = clampN(native[TP_SATURATE] + (timbre - 0.5f) * 0.6f, 0.f, 1.f);
		motor.wowAmount = 30.f * clampN(native[TP_WOW], 0.f, 1.f);
		float speed = motor.step(10.f, true) / 10.f;

		// The write head: what the tape held, worn by one pass, and the input.
		size_t k = static_cast<size_t>(w) * 2;
		float g = clampN(feed, 0.f, 1.f);
		float keep = 1.f - 0.12f * degrade;
		if (degrade != lastDegrade) {
			lastDegrade = degrade;
			cutK = 1.f - std::exp(-2.f * 3.14159265f * (14000.f - 12500.f * degrade) / sr);
		}
		float cut = cutK;
		lpL += (buf[k] - lpL) * cut;
		lpR += (buf[k + 1] - lpR) * cut;
		// The tape saturates at 5 V / drive: whatever is fed, it never holds more.
		float drive = 1.f + 2.f * sat;
		keep = keep * (1.f - 0.02f * (1.f - degrade) * g);  // a pass fed at full makes room for what comes
		float hiss = 0.02f * native[TP_HISS] * noise();
		float oldL = re201::softClip(lpL * keep * drive, 5.f) / drive + hiss;
		float oldR = re201::softClip(lpR * keep * drive, 5.f) / drive + hiss;
		if (capturing) {
			buf[k] = inL;
			buf[k + 1] = inR;
			if (--captureLeft <= 0)
				capturing = false;
		}
		else {
			buf[k] = oldL + g * 0.5f * inL;
			buf[k + 1] = oldR + g * 0.5f * inR;
		}
		level += (std::fabs(buf[k]) + std::fabs(buf[k + 1]) - level) * 2e-5f;
		// The copy at half the band, centred on the place kHalfSide behind.
		if (len > 2 * kHalfSide + 1) {
			int p = w - kHalfSide;
			if (p < 0)
				p += len;
			float hl = 0.f, hr = 0.f;
			int q = p - kHalfSide;
			if (q < 0)
				q += len;
			for (int j = 0; j <= 2 * kHalfSide; j++) {
				hl += halfTap[j] * buf[static_cast<size_t>(q) * 2];
				hr += halfTap[j] * buf[static_cast<size_t>(q) * 2 + 1];
				q = q + 1 >= len ? 0 : q + 1;
			}
			half[static_cast<size_t>(p) * 2] = hl;
			half[static_cast<size_t>(p) * 2 + 1] = hr;
		}
		w = w + 1 >= len ? 0 : w + 1;

		// Drops of level now and then.
		if (dropLeft > 0) {
			if (--dropLeft == 0)
				dropTarget = 1.f;
		}
		else if (native[TP_DROPOUT] > 0.f && (noise() * 0.5f + 0.5f) < native[TP_DROPOUT] * 0.4f / sr) {
			dropTarget = 0.25f + 0.5f * (noise() * 0.5f + 0.5f);
			dropLeft = static_cast<int>(sr * (0.05f + 0.25f * (noise() * 0.5f + 0.5f)));
		}
		drop += (dropTarget - drop) * dropK;

		// The play heads.
		float dist = clampN(native[TP_HEAD] + (position - 0.5f), 0.02f, 0.98f) * static_cast<float>(len);
		outL = outR = 0.f;
		bool analog = core::analogOn();
		for (int v = 0; v < kRows; v++) {
			if (amp[v] <= 0.f) {
				headOn[v] = false;
				continue;
			}
			if (!headOn[v]) {
				head[v] = static_cast<double>(w) - dist;
				headOn[v] = true;
			}
			head[v] += static_cast<double>(ratio[v] * speed);
			if (head[v] >= len)
				head[v] -= len;
			if (head[v] < 0.0)
				head[v] += len;
			float rate = ratio[v] * speed;
			if (analog && rate > 1.001f) {
				// Faster than written: towards the copy at half the band, by octaves.
				float f = std::min(1.f, std::log2(rate));
				float l = read(head[v], 0), r = read(head[v], 1);
				outL += amp[v] * (l + f * (readFrom(half, head[v], 0) - l));
				outR += amp[v] * (r + f * (readFrom(half, head[v], 1) - r));
			}
			else {
				outL += amp[v] * read(head[v], 0);
				outR += amp[v] * read(head[v], 1);
			}
		}
		outL *= drop;
		outR *= drop;
	}

	static float clampN(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
};

}  // namespace brume
