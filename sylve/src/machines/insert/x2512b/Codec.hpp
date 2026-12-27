#pragma once
// (lot 2512b, effets) CODEC: the sound as a bad link leaves it: partials that come
// and go, bubbles, a call that drops. CRUSH and GENLOSS spoil samples and tape;
// SPECTRAL holds and blurs; here, frame after frame, what a coder with too few
// bits would keep.
//
// A place among Sylve's effects of today, not a replica. Goodhertz's manual
// (ref/moteurs/codec/SOURCES.md) for what such an effect offers: loss, speed (slow
// smears, fast garbles), the inverse (only what was taken away), a phase jitter,
// packets lost or repeated, a reverb before. (est.), its own: the frames (21 ms at
// 48 kHz, four over one another), 21 bands of the ear, a step a band set by the
// band and by the whole, the level given back.
#include "../sons3/Fft.hpp"
#include "../x2412b/Parts.hpp"

namespace ins27 {
using sons4::clamp01;
constexpr const char* kLabelsCodecMode[] = {"LOSS", "INVERSE", "JITTER"};
constexpr const char* kLabelsCodecFill[] = {"GAPS", "REPEAT"};

struct CodecFx {
	static constexpr int kBands = 21;
	static constexpr float kEdge[kBands + 1] = {0.f, 100.f, 200.f, 300.f, 400.f, 510.f, 630.f, 770.f, 920.f, 1080.f, 1270.f, 1480.f, 1720.f, 2000.f, 2320.f, 2700.f, 3150.f, 3700.f, 4400.f, 5800.f, 9500.f, 30000.f};
	int n = 1024, hop = 256, w = 0, since = 0;
	float sr = 48000.f, makeup = 1.f, space = 0.f;
	sons3::Fft fft;
	std::vector<sons3::Cpx> z, last;
	std::vector<float> win, in[2], out[2], mag[2], turn;
	int band[kBands + 1] = {}, packet = 0, repeats = 0;
	bool lost = false, had = false;
	ins25::Rng rng;
	ins25::SmallVerb verb;
	float damp = 1.f;
	bool room = false;  // SPACE is up, or going down
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		n = sr < 70000.f ? 1024 : (sr < 140000.f ? 2048 : 4096);
		hop = n / 4;
		const size_t m = static_cast<size_t>(n);
		fft.init(n);
		z.assign(m, sons3::Cpx());
		last.assign(m, sons3::Cpx());
		win.resize(m);
		for (int i = 0; i < n; i++)
			win[static_cast<size_t>(i)] = std::sqrt(0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(i) / static_cast<float>(n)));
		for (int c = 0; c < 2; c++) {
			in[c].assign(m, 0.f);
			out[c].assign(m, 0.f);
			mag[c].assign(m / 2 + 1, 0.f);
		}
		turn.assign(m / 2 + 1, 0.f);
		for (int b = 0; b <= kBands; b++)
			band[b] = std::min(n / 2, static_cast<int>(kEdge[b] * static_cast<float>(n) / sr + 0.5f));
		band[kBands] = n / 2;
		verb.setSampleRate(sr);
		damp = 1.f - std::exp(-6.2831853f * 6000.f / sr);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			std::fill(in[c].begin(), in[c].end(), 0.f);
			std::fill(out[c].begin(), out[c].end(), 0.f);
			std::fill(mag[c].begin(), mag[c].end(), 0.f);
		}
		std::fill(turn.begin(), turn.end(), 0.f);
		std::fill(last.begin(), last.end(), sons3::Cpx());
		verb.reset();
		room = false;
		w = since = packet = repeats = 0;
		makeup = 1.f;
		lost = had = false;
	}
	int latency() const { return n; }
	static float topHz(float v) { return sons4::expMap(v, 1200.f, 20000.f); }

	void frame(const float* q) {
		const float loss = clamp01(q[0]), speed = clamp01(q[1]), drops = clamp01(q[4]);
		const int mode = sons4::pos(q[2], 3);
		const bool fill = q[5] > 0.5f;
		// A packet is four frames (21 ms): it comes, or it does not.
		if (--packet <= 0) {
			packet = 4;
			lost = drops > 0.001f && rng.uni() < 0.75f * drops;
			if (!lost)
				repeats = 0;
		}
		const float unit = 1.f / (2.f * static_cast<float>(n));
		auto add = [&](const std::vector<sons3::Cpx>& d, float g) {
			for (int i = 0; i < n; i++) {
				const size_t k = static_cast<size_t>((w + i) & (n - 1));
				const float a = g * win[static_cast<size_t>(i)];
				out[0][k] += a * d[static_cast<size_t>(i)].re;
				out[1][k] += a * d[static_cast<size_t>(i)].im;
			}
		};
		if (lost) {
			// The last good frame over and over (its own buzz), going away; or nothing.
			if (fill && had && repeats < 24)
				add(last, unit * std::exp2(-0.2f * static_cast<float>(repeats++)));
			return;
		}
		float e = 0.f;
		for (int i = 0; i < n; i++) {
			const size_t k = static_cast<size_t>((w + i) & (n - 1)), j = static_cast<size_t>(i);
			z[j].re = win[j] * in[0][k];
			z[j].im = win[j] * in[1][k];
			e += z[j].re * z[j].re + z[j].im * z[j].im;
		}
		if (e < 1e-9f * static_cast<float>(n)) {  // nothing: nothing
			for (auto& m : mag)
				std::fill(m.begin(), m.end(), 0.f);
			had = false;
			return;
		}
		fft.forward(z.data());
		const int half = n / 2, top = std::min(half - 1, static_cast<int>(topHz(q[3]) * static_cast<float>(n) / sr));
		// The two sides out of the one transform; what is heard of both decides.
		float whole = 0.f, peak[kBands] = {};
		for (int b = 0; b < kBands; b++) {
			for (int i = std::max(1, band[b]); i < band[b + 1]; i++) {
				const sons3::Cpx &a = z[static_cast<size_t>(i)], &d = z[static_cast<size_t>(n - i)];
				peak[b] = std::max(peak[b], a.re * a.re + a.im * a.im + d.re * d.re + d.im * d.im);
			}
			peak[b] = std::sqrt(0.5f * peak[b]);
			whole = std::max(whole, peak[b]);
		}
		// Slow: what was stays (a smear); fast: every frame decides anew.
		const float keep = mode == 2 ? 0.f : 0.93f * (1.f - speed) * (1.f - 0.3f * speed);
		// The step: 60 dB under the band's peak with no loss, about the peak itself at the end (one partial left).
		const float under = std::exp2(-10.f + 9.9f * std::pow(loss, 0.6f)) * (loss < 0.004f ? 0.f : 1.f), slope = 0.55f * loss;
		float was = 0.f, is = 0.f;
		for (int b = 0; b < kBands; b++) {
			const float step = under * std::pow(peak[b] + 1e-9f, 1.f - slope) * std::pow(whole + 1e-9f, slope);
			for (int i = std::max(1, band[b]); i < band[b + 1]; i++) {
				const size_t p = static_cast<size_t>(i), m = static_cast<size_t>(n - i);
				const sons3::Cpx a = z[p], d = z[m];
				sons3::Cpx s[2] = {{0.5f * (a.re + d.re), 0.5f * (a.im - d.im)}, {0.5f * (a.im + d.im), 0.5f * (d.re - a.re)}};
				float ang = 0.f;
				if (mode == 2) {
					if (rng.uni() < 0.04f + 0.96f * speed * speed)
						turn[p] = 3.1415927f * loss * rng.bi();
					ang = turn[p];
				}
				for (int c = 0; c < 2; c++) {
					const float v = std::sqrt(s[c].re * s[c].re + s[c].im * s[c].im);
					was += v * v;
					float y = v;
					if (mode != 2 && step > 0.f) {
						y = step * std::floor(v / step + 0.5f);
						if (mode == 1)
							y = std::fabs(v - y);
					}
					if (i > top)
						y = 0.f;
					y += keep * (mag[c][p] - y);
					if (y < 1e-7f)
						y = 0.f;
					mag[c][p] = y;
					is += y * y;
					const float g = v > 1e-9f ? y / v : 0.f;
					s[c].re *= g;
					s[c].im *= g;
					if (ang != 0.f) {
						const float co = std::cos(ang), si = std::sin(ang), re = s[c].re * co - s[c].im * si;
						s[c].im = s[c].re * si + s[c].im * co;
						s[c].re = re;
					}
				}
				z[p] = {s[0].re - s[1].im, s[0].im + s[1].re};
				z[m] = {s[0].re + s[1].im, s[1].re - s[0].im};
			}
		}
		z[0] = z[static_cast<size_t>(half)] = sons3::Cpx();
		fft.inverse(z.data());
		const float want = std::min(mode == 1 ? 9.f : 5.f, std::sqrt((was + 1e-9f) / (is + 1e-9f)));
		makeup += (want < 0.7f * makeup ? 1.f : 0.12f) * (want - makeup);  // (down at once: LOSS turned back)
		for (int i = 0; i < n; i++) {
			last[static_cast<size_t>(i)].re = makeup * z[static_cast<size_t>(i)].re;
			last[static_cast<size_t>(i)].im = makeup * z[static_cast<size_t>(i)].im;
		}
		had = true;
		add(last, unit);
	}
	/// q: LOSS, SPEED, MODE, BAND, DROPS, FILL, SPACE.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		space += (clamp01(q[6]) - space) * (50.f / sr);
		float a = 0.f, b = 0.f;
		if (q[6] > 0.f || space >= 1e-9f) {
			room = true;
			verb.process(l, r, 0.84f, damp, a, b);
		}
		else {
			space = 0.f;
			if (room)
				verb.reset();
			room = false;
		}
		const size_t k = static_cast<size_t>(w);
		in[0][k] = l + 0.8f * space * a;
		in[1][k] = r + 0.8f * space * b;
		l = out[0][k];
		r = out[1][k];
		out[0][k] = out[1][k] = 0.f;
		w = (w + 1) & (n - 1);
		if (++since >= hop) {
			since = 0;
			frame(q);
		}
		if (mono)
			r = l = 0.5f * (l + r);
	}
};

}  // namespace ins27
