#pragma once
// (lot 2812, effets) CLEANUP: a take made clean. The hiss under it, the hum of the mains, the clicks, the tail of the
// room it was recorded in. LISTEN plays what is taken away: words or notes in it say that it goes too far.
//
// A place among Sylve's effects, not a replica. The hiss: the least of each frequency over a second and a half
// (R. Martin, "Noise Power Spectral Density Estimation Based on Optimal Smoothing and Minimum Statistics", IEEE Trans.
// Speech and Audio Processing 9(5), 2001), and a gain that remembers the frame before (Y. Ephraim and D. Malah, 1984),
// which is what keeps it from chirping. The tail: what was there 50 ms before, let down as a room does (K. Lebart and
// others, Acta Acustica 87, 2001). (est.): the median across the frequencies, so that a held note, thin, is never
// taken for hiss, which is wide; the clicks. 1024 points, a frame each 256: 21 ms late at 48 kHz, said.
#include "../sons3/Fft.hpp"
#include "../x2612/Common.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ins30 {
constexpr const char* kLabelsLearn[2] = {"AUTO", "HOLD"};
constexpr const char* kLabelsHum[3] = {"OFF", "50 HZ", "60 HZ"};

/// The clicks: what jumps far above the sound around it for less than 2 ms is drawn again, from one edge to the other.
struct Unclick {
	static constexpr int kAhead = 160;
	float d[2][512] = {};
	int w = 0, bad = 0;  // `bad`: samples of the click still to go under the pen
	float env = 0.f, x1 = 0.f, x2 = 0.f, from[2] = {}, to[2] = {}, in[2] = {}, away[2] = {};
	int len = 1, done = 0;
	void reset() { *this = Unclick(); }
	/// late by kAhead samples, always
	void run(float& l, float& r, float amount, float sr) {
		w = (w + 1) & 511;
		d[0][w] = l, d[1][w] = r;
		const float x = 0.5f * (l + r), jump = std::fabs(x - 2.f * x1 + x2);
		x2 = x1, x1 = x;
		const float over = 40.f - 32.f * amount;
		const int most = std::min(kAhead - 24, static_cast<int>(0.002f * sr));
		if (amount > 0.004f && jump > over * env + 0.01f) {
			if (since >= most)
				first = count;
			since = 0;
		}
		else
			since = std::min(since + 1, 1 << 20);
		env += (jump > env ? 60.f : 200.f) / sr * (std::min(jump, 6.f * env + 1e-4f) - env);
		// Its end is known, and it was short: from 4 samples before to 8 after.
		if (since == 24 && count - 24 - first < most - 24) {
			const int a = static_cast<int>(count - first) + 4, b = 24 - 8;  // samples behind the pen's front
			if (a < kAhead) {
				len = a - b;
				bad = kAhead - a;  // in so many samples the pen is there
				armed = true;
				for (int s = 0; s < 2; s++) {
					from[s] = d[s][(w - a) & 511], to[s] = d[s][(w - b) & 511];
					in[s] = from[s] - d[s][(w - a - 1) & 511], away[s] = d[s][(w - b + 1) & 511] - to[s];
				}
				done = 0;
			}
		}
		count++;
		l = d[0][(w - kAhead) & 511], r = d[1][(w - kAhead) & 511];
		if (armed) {
			if (bad > 0)
				bad--;
			else {
				const float t = static_cast<float>(++done) / static_cast<float>(len);
				l = pen(0, t), r = pen(1, t);
				if (done >= len)
					armed = false;
			}
		}
	}
	/// From one edge to the other, leaving and arriving on their slopes (C. Hermite).
	float pen(int s, float t) const {
		const float u = 1.f - t, n = static_cast<float>(len);
		return from[s] * (1.f + 2.f * t) * u * u + to[s] * t * t * (3.f - 2.f * t) + n * t * u * (in[s] * u - away[s] * t);
	}
	int64_t count = 0, first = 0;
	int since = 1 << 20;
	bool armed = false;
};

struct CleanupFx {
	static constexpr float kUp = 3.7f;  // measured on white noise
	static constexpr int kN = 1024, kHop = 256, kBins = kN / 2 + 1, kSlots = 8, kBack = 12;
	sons3::Fft fft;
	sons3::Cpx z[kN];
	float win[kN], in[2][kN], out[2][kN], dry[2][kN + Unclick::kAhead];
	float now[kBins], low[kBins], lows[kSlots][kBins], hiss[kBins], gain[kBins], was[kBins], tail[kBins], past[kBack][kBins];
	float sr = 48000.f;
	double ton[2][8][2] = {}, nb[8][3] = {};  // so narrow that a float loses them
	int at = 0, hop = 0, dryAt = 0, slot = 0, frame = 0, inSlot = 0, backAt = 0, humOf = -1, perSlot = 35, learnt = 0, heard = 0;
	Unclick click;
	ins28::Knobs<4> k;  // HISS, SENS, TAIL, CLICKS
	CleanupFx() {
		fft.init(kN);
		for (int i = 0; i < kN; i++)
			win[i] = std::sqrt(0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(i) / kN));
		reset();
	}
	static constexpr int latency() { return kN - 1 + Unclick::kAhead; }
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		perSlot = std::max(4, static_cast<int>(0.19f * sr / kHop));
		reset();
	}
	void reset() {
		std::memset(in, 0, sizeof(in)), std::memset(out, 0, sizeof(out)), std::memset(dry, 0, sizeof(dry)), std::memset(ton, 0, sizeof(ton));
		std::memset(now, 0, sizeof(now)), std::memset(hiss, 0, sizeof(hiss)), std::memset(was, 0, sizeof(was)), std::memset(tail, 0, sizeof(tail)), std::memset(past, 0, sizeof(past));
		std::fill(gain, gain + kBins, 1.f), std::fill(low, low + kBins, 1e9f);
		for (auto& s : lows)
			std::fill(s, s + kBins, 1e9f);
		at = hop = dryAt = slot = frame = inSlot = backAt = learnt = heard = 0;
		humOf = -1;
		click.reset();
		k.reset();
	}
	/// The hiss: the least of a second and a half, then the middle one of its neighbours.
	void learn(bool hold) {
		if (hold && learnt >= kSlots * perSlot)  // held from a saved session: it hears a second and a half first
			return;
		// Not from a silence made by a machine (between two clips), nor from the first frames, still half empty.
		float all = 0.f;
		for (int b = 0; b < kBins; b++)
			all += now[b];
		heard = all > 1e-4f ? std::min(heard + 1, 1000) : 0;
		if (heard < 16)
			return;
		for (int b = 0; b < kBins; b++)
			low[b] = std::min(low[b], now[b]);
		learnt = std::min(learnt + 1, 1 << 20);
		if (++inSlot >= perSlot) {
			inSlot = 0;
			std::memcpy(lows[slot], low, sizeof(low));
			slot = (slot + 1) % kSlots;
			std::fill(low, low + kBins, 1e9f);
		}
		if (++frame & 7)
			return;
		float least[kBins];
		for (int b = 0; b < kBins; b++) {
			least[b] = low[b];
			for (const auto& s : lows)
				least[b] = std::min(least[b], s[b]);
		}
		constexpr int kSide = 10;
		for (int b = 0; b < kBins; b += 4) {
			float near[2 * kSide + 1];
			int n = 0;
			for (int j = std::max(1, b - kSide); j <= std::min(kBins - 2, b + kSide); j++)
				near[n++] = least[j];
			std::nth_element(near, near + n / 2, near + n);
			const float m = kUp * near[n / 2];  // the least of many is under the middle: by so much
			for (int j = b; j < std::min(kBins, b + 4); j++)
				hiss[j] += (m < hiss[j] ? 1.f : learnt < 2 * perSlot ? 0.5f : 0.12f) * (std::min(m, 1e6f) - hiss[j]);  // down at once: a note held it too high
		}
	}
	void turn(const float* q) {
		for (int i = 0; i < kN; i++) {
			const int j = (at + i) & (kN - 1);
			z[i].re = win[i] * in[0][j], z[i].im = win[i] * in[1][j];
		}
		fft.forward(z);
		float power[kBins];
		for (int b = 0; b < kBins; b++) {
			const sons3::Cpx &a = z[b], &c = z[(kN - b) & (kN - 1)];
			power[b] = 0.5f * (a.re * a.re + a.im * a.im + c.re * c.re + c.im * c.im) + 1e-12f;  // both sides together
			now[b] += (frame == 0 && learnt == 0 ? 1.f : 0.2f) * (power[b] - now[b]);
		}
		learn(q[2] > 0.5f);
		const float floor_ = std::pow(10.f, -1.6f * k[0]), more = std::exp2(4.f * (k[1] - 0.5f)), wet = k[2];
		// What the room still says: 50 ms ago, less what it lost since.
		const int ago = std::min(kBack - 1, std::max(1, static_cast<int>(0.05f * sr / kHop)));
		const float t60 = 0.3f + 1.1f * wet, lose = std::pow(10.f, -6.f * 0.05f / t60), hold = std::pow(10.f, -6.f * kHop / (sr * t60));
		const float* old = past[(backAt + kBack - ago) % kBack];
		const float least = std::min(floor_, std::pow(10.f, -0.9f * wet));
		for (int b = 0; b < kBins; b++) {
			tail[b] = std::max(hold * tail[b], lose * old[b]);
			const float n = (k[0] > 0.004f ? more * hiss[b] : 0.f) + 0.8f * wet * tail[b] + 1e-12f;
			const float post = power[b] / n, prior = 0.96f * was[b] / n + 0.04f * std::max(0.f, post - 1.f);
			const float g = prior / (1.f + prior);
			was[b] = g * g * power[b];
			gain[b] = g;
		}
		std::memcpy(past[backAt], power, sizeof(power));
		backAt = (backAt + 1) % kBack;
		float before = gain[0];
		for (int b = 0; b < kBins; b++) {  // the neighbours together: no lone frequency that chirps
			const float g = 0.25f * before + 0.5f * gain[b] + 0.25f * gain[std::min(b + 1, kBins - 1)];
			before = gain[b];
			const float s = std::max(least, g) / (2.f * kN);
			z[b].re *= s, z[b].im *= s;
			if (b && b < kN / 2)
				z[kN - b].re *= s, z[kN - b].im *= s;
		}
		fft.inverse(z);
		for (int i = 0; i < kN; i++) {
			const int j = (at + i) & (kN - 1);
			out[0][j] += win[i] * z[i].re, out[1][j] += win[i] * z[i].im;
		}
	}
	/// Eight holes under 2 Hz wide: they need half a second to close on the hum, and a note beside it goes through.
	void hum(float& l, float& r, int which) {
		if (which != humOf) {
			humOf = which;
			for (int h = 0; h < 8 && which; h++) {
				const double f = (which == 1 ? 50.0 : 60.0) * (h + 1), w = 6.283185307179586 * f / sr, al = std::sin(w) * (0.7 + 0.15 * h) / (2.0 * f), a0 = 1.0 / (1.0 + al);
				nb[h][0] = a0, nb[h][1] = -2.0 * std::cos(w) * a0, nb[h][2] = (1.0 - al) * a0;
			}
		}
		if (!which)
			return;
		float* x[2] = {&l, &r};
		for (int s = 0; s < 2; s++) {
			double v = *x[s];
			for (int h = 0; h < 8; h++) {
				double* m = ton[s][h];
				const double y = nb[h][0] * v + m[0];
				m[0] = nb[h][1] * (v - y) + m[1];
				m[1] = nb[h][0] * v - nb[h][2] * y;
				v = y;
			}
			*x[s] = static_cast<float>(v);
		}
	}
	/// q: HISS, SENS, LEARN, TAIL, HUM, CLICKS, LISTEN.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		const float moved[4] = {q[0], q[1], q[3], q[5]};
		k.run(moved, sr);
		constexpr int kDry = kN + Unclick::kAhead;
		dry[0][dryAt] = l, dry[1][dryAt] = r;
		dryAt = dryAt + 1 >= kDry ? 0 : dryAt + 1;  // the oldest: as late as the rest
		const float dl = dry[0][dryAt], dr = dry[1][dryAt];
		hum(l, r, sons4::pos(q[4], 3));
		click.run(l, r, k[3], sr);
		in[0][at] = l, in[1][at] = r;
		at = (at + 1) & (kN - 1);
		if (++hop >= kHop)
			hop = 0, turn(q);
		const int o = at;
		l = out[0][o], r = out[1][o];
		out[0][o] = out[1][o] = 0.f;
		if (q[6] > 0.5f)
			l = dl - l, r = dr - r;
	}
};
}  // namespace ins30
