#pragma once
// The pieces of the audio tracks, played: from the song's tick, quantum after quantum, to samples.
// Pure C++, as ArrangePlay.hpp (app/tests/audio_check.cpp). Audio thread: nothing is allocated.
#include "AudioClips.hpp"
#include "SoundFile.hpp"
#include <cmath>
#include <cstring>

namespace appeng {

/// A piece ready to be played.
struct Piece {
	int track = 0;
	int32_t t = 0, len = 0, in = 0, loop = 0;
	double bpm = 120.0;
	bool follow = true;
	float gain = 1.f;   // of the 16 bits of `s`, to volts
	int32_t fadeIn = 0, fadeOut = 0;
	const Sound* s = nullptr;
	int64_t round = 0;  // samples of the loop, 0: none
};
struct Score {
	std::vector<Piece> pieces;       // by track, then by place
	int first[arr::kAudioTracks + 1] = {};
	uint32_t tracks = 0;             // a bit each
	std::vector<double> clock{0.0};  // seconds of the song at each beat
	std::vector<float> rise;         // half a frame of the window
	float rate = 48000.f;
	int hop = 960, tol = 600, thin = 4;
	static constexpr int kFrame = 4096;
	void at(float r) {
		rate = std::max(8000.f, r);
		hop = std::min(kFrame - 64, int(std::lround(0.01 * rate)) * 2), tol = int(std::lround(0.0125 * rate)), thin = std::max(1, int(std::lround(rate / 12000.f)));
		rise.resize(size_t(hop));
		for (int k = 0; k < hop; k++) rise[size_t(k)] = float(0.5 - 0.5 * std::cos(sound::kPi * (k + 0.5) / hop));
	}
	/// `volts`: a sample of the file at its loudest.
	void add(const arr::AudioClip& c, const Sound& s, float db, float volts) {
		Piece q;
		q.track = c.track, q.t = c.t, q.len = c.len, q.in = c.in, q.loop = c.loop, q.bpm = std::min(999.0, std::max(20.0, c.bpm)), q.follow = c.follow;
		q.gain = volts * s.scale * std::pow(10.f, std::min(36.f, std::max(-96.f, db)) / 20.f);
		q.fadeIn = c.fadeIn, q.fadeOut = c.fadeOut, q.s = &s;
		q.round = c.loop > 0 ? std::max<int64_t>(3 * hop, std::llround(c.loop * 60.0 / (q.bpm * arr::kBeat) * rate)) : 0;
		pieces.push_back(q);
	}
	void ready() {
		std::stable_sort(pieces.begin(), pieces.end(), [](const Piece& a, const Piece& b) { return a.track != b.track ? a.track < b.track : a.t < b.t; });
		size_t at = 0;
		for (int k = 0; k <= arr::kAudioTracks; k++) {
			while (at < pieces.size() && pieces[at].track < k) at++;
			first[k] = int(at);
		}
	}
};

struct Voices {
	struct Head {
		bool on = false;
		Piece p;
		int64_t a = 0, b = 0;  // samples of the sound: the frame that goes down (from a + hop), the one that comes up (from b)
		int j = 0;             // samples since this one came
		int in = 0, out = 0;   // of a short fade, left
		float env = 0.f, step = 0.f;
	};
	static constexpr int kDying = 3, kShort = 72, kFade = 160, kFrame = Score::kFrame;
	struct Voice { Head now; Head old[kDying]; };
	const Score* score = nullptr;
	Voice voice[arr::kAudioTracks];
	bool was = false;     // it played
	int32_t song = 0;     // the last tick of the song
	int since = 0;        // samples since it came
	double spt = 857.0;   // samples a tick
	int outro = 0;
	float ref_[kFrame], cand_[3 * kFrame];

	void use(const Score* s) {
		if (score && s && score->hop != s->hop) for (Voice& v : voice) v = Voice();  // another rate
		score = s;
	}
	/// `n` samples added to `l[track]`, `r[track]`. on: the song plays; at: the sample its tick `tick` comes at, -1: it goes on;
	/// last: it stopped by itself a tick before its end, that tick is still heard; off: tracks that are silent.
	void run(int n, bool on, int at, int32_t tick, bool last, float bpm, uint32_t off, float* const* l, float* const* r) {
		if (!score) { was = on, song = tick; return; }
		if (on) spt = score->rate * 60.0 / (std::max(1.f, bpm) * arr::kBeat);
		if (!on && was) outro = last ? std::max(0, int(2.0 * spt - since)) : 0;  // the tick that has just come, whole
		const int upTo = on ? n : std::min(n, outro);
		auto part = [&](int from, int to, int s) {
			if (to <= from) return;
			for (int k = 0; k < arr::kAudioTracks; k++) {
				Voice& v = voice[k];
				if (!((score->tracks >> k) & 1u)) { v.now.on = false; for (Head& h : v.old) h.on = false; continue; }
				if (v.now.on) play(v.now, l[k], r[k], from, to, s);
				for (Head& h : v.old) if (h.on) play(h, l[k], r[k], from, to, s);
			}
		};
		part(0, at >= 0 ? at : upTo, since);
		if (at >= 0) {
			const bool jumped = !was || tick != song + 1;
			song = tick, turn(jumped, off), since = 0;
			part(at, n, 0);
			since = n - at;
		}
		else since += n;
		if (!on) {
			outro -= upTo;
			if (upTo < n || outro <= 0) for (Voice& v : voice) drop(v);
			part(upTo, n, since);
		}
		was = on;
	}

private:
	static float envelope(const Piece& p, int32_t s) {
		float g = 1.f;
		const int32_t a = s - p.t, b = p.t + p.len - s;
		if (p.fadeIn > 0 && a < p.fadeIn) g *= std::sin(float(sound::kPi / 2) * float(std::max(0, a)) / float(p.fadeIn));
		if (p.fadeOut > 0 && b < p.fadeOut) g *= std::sin(float(sound::kPi / 2) * float(std::max(0, b)) / float(p.fadeOut));
		return g * p.gain;
	}
	static void read(const Piece& p, int64_t i, float& l, float& r) {
		const Sound& s = *p.s;
		l = r = 0.f;
		auto one = [&](int64_t k, float g) {
			if (k < 0 || k >= s.frames) return;
			const int16_t* d = &s.data[size_t(k) * size_t(s.channels)];
			l += g * d[0], r += g * d[s.channels - 1];
		};
		if (p.round > 0) {
			if (i < 0) i = i % p.round + p.round;
			if (i >= p.round) {  // it comes round: under its start, what the file goes on with
				i %= p.round;
				if (i < kShort && p.round + i < s.frames) {
					const float u = (float(i) + 0.5f) / kShort;
					one(i, u), one(p.round + i, 1.f - u);
					return;
				}
			}
		}
		one(i, 1.f);
	}
	static float mono(const Piece& p, int64_t i) {
		float l, r;
		read(p, i, l, r);
		return l + r;
	}
	double wanted(const Piece& p, double s) const {
		const double own = 60.0 / (p.bpm * arr::kBeat);  // seconds of the file a tick
		double sec;
		if (p.follow) {
			sec = p.in + (s - p.t);
			if (p.loop > 0) sec = std::fmod(std::max(0.0, sec), double(p.loop));
			sec *= own;
		}
		else {
			auto at = [&](double x) {
				const double b = std::min(double(score->clock.size()) - 1.001, std::max(0.0, x / arr::kBeat));
				const size_t k = size_t(b);
				return score->clock[k] + (score->clock[k + 1] - score->clock[k]) * (b - double(k));
			};
			sec = p.in * own + at(s) - at(p.t);
			if (p.loop > 0) sec = std::fmod(std::max(0.0, sec), p.loop * own);
		}
		return sec * score->rate;
	}
	const Piece* pieceAt(int track, int32_t s) const {
		const Piece *a = score->pieces.data() + score->first[track], *b = score->pieces.data() + score->first[track + 1];
		const Piece* it = std::upper_bound(a, b, s, [](int32_t x, const Piece& p) { return x < p.t; });
		return it != a && s < std::prev(it)->t + std::prev(it)->len ? std::prev(it) : nullptr;
	}
	void begin(Head& h, const Piece& p, int32_t s) {
		h = Head();
		h.on = true, h.p = p;
		h.b = std::llround(wanted(p, s)), h.a = h.b - score->hop;  // whole from its first sample
		h.in = h.b < kShort || (s == p.t && p.fadeIn > 0) ? 0 : kShort;
		h.env = envelope(p, s);
	}
	void drop(Voice& v) {
		if (!v.now.on) return;
		Head* to = &v.old[0];
		for (Head& h : v.old) if (!h.on || (to->on && h.out < to->out)) to = &h;
		*to = v.now;
		to->out = kFade, to->step = 0.f;
		v.now.on = false;
	}
	/// Where the sound best goes on from `natural`, around `nominal`.
	int64_t best(const Piece& p, int64_t natural, int64_t nominal) {
		const int th = score->thin, hop = score->hop, m = std::min(hop / th, kFrame), q = std::min(score->tol / th, kFrame);
		float own = 1.f;
		for (int i = 0; i < m; i++) ref_[i] = mono(p, natural + int64_t(i) * th), own += ref_[i] * ref_[i];
		for (int i = 0; i < m + 2 * q; i++) cand_[i] = mono(p, nominal + int64_t(i - q) * th);
		double e = 1.0;  // what is taken off it was put on it: no float
		for (int i = 0; i < m; i++) e += double(cand_[i]) * cand_[i];
		int at = q;
		float top = -1e9f;
		for (int c = 0; c <= 2 * q; c++) {
			float x = 0.f;
			const float* y = cand_ + c;
			for (int i = 0; i < m; i++) x += ref_[i] * y[i];
			const float d = float(c - q) / float(q), s = x / std::sqrt(own * std::max(1.f, float(e))) - 0.15f * d * d;
			if (s > top) top = s, at = c;
			if (c < 2 * q) e += double(cand_[c + m]) * cand_[c + m] - double(cand_[c]) * cand_[c];
		}
		const int64_t from = nominal + int64_t(at - q) * th - th;
		if (th < 2) return from + th;
		const int half = hop / 2;
		for (int i = 0; i < half; i++) ref_[i] = mono(p, natural + 2 * i);
		for (int i = 0; i < hop + 2 * th; i++) cand_[i] = mono(p, from + i);
		int fine = th;
		top = -1e30f;
		for (int c = 0; c <= 2 * th; c++) {
			float x = 0.f, y = 1.f;
			for (int i = 0; i < half; i++) x += ref_[i] * cand_[c + 2 * i], y += cand_[c + 2 * i] * cand_[c + 2 * i];
			if (const float s = x / std::sqrt(y); s > top) top = s, fine = c;
		}
		return from + fine;
	}
	/// The next frame, the song being at `s`.
	void next(Head& h, double s) {
		const int hop = score->hop;
		h.a = h.b, h.j = 0;
		const int64_t round = h.p.round;
		if (round > 0 && h.a >= round + kShort) h.a -= round;
		const int64_t natural = h.a + hop;
		h.b = natural;
		if (h.out > 0 || !h.p.follow || (!round && natural >= h.p.s->frames)) return;
		double d = wanted(h.p, s) - double(natural);
		if (round > 0) d = std::remainder(d, double(round));
		if (std::fabs(d) > 0.001 * score->rate) h.b = best(h.p, natural, natural + std::llround(d));
	}
	void play(Head& h, float* l, float* r, int from, int to, int since) {
		const float* rise = score->rise.data();
		const int hop = score->hop;
		for (int k = from; k < to; k++) {
			if (h.j >= hop) next(h, song + std::min(1.0, (since + k - from) / spt));
			float x, y;
			read(h.p, h.b + h.j, x, y);
			if (h.b != h.a + hop) {
				float x0, y0;
				read(h.p, h.a + hop + h.j, x0, y0);
				const float u = rise[h.j];
				x = x0 + (x - x0) * u, y = y0 + (y - y0) * u;
			}
			float g = h.env;
			if (h.in > 0) g *= 1.f - float(h.in) / kShort, h.in--;
			if (h.out > 0) {
				g *= float(h.out) / kFade;
				if (--h.out == 0) return void(h.on = false);
			}
			l[k] += x * g, r[k] += y * g;
			h.env = std::max(0.f, h.env + h.step), h.j++;
		}
	}
	/// The song has come to the tick song: what each track plays there. `jumped`: not the one after the last.
	void turn(bool jumped, uint32_t off) {
		for (int k = 0; k < arr::kAudioTracks; k++) {
			Voice& v = voice[k];
			const Piece* p = (off >> k) & 1u ? nullptr : pieceAt(k, song);
			if (v.now.on) {
				bool on = p && !jumped && p->s == v.now.p.s && p->round == v.now.p.round && p->follow == v.now.p.follow;
				if (on && (p->follow || p->t != v.now.p.t || p->in != v.now.p.in)) {
					double d = wanted(*p, song) - double(v.now.b + v.now.j);
					if (p->round > 0) d = std::remainder(d, double(p->round));
					const double own = p->follow ? score->rate * 60.0 / (p->bpm * arr::kBeat) / spt : 1.0;  // what the file goes by while the song goes one
					on = std::fabs(d) < score->tol + 0.003 * score->rate + score->hop * std::fabs(own - 1.0);
				}
				if (on) v.now.p = *p;
				else drop(v);
			}
			if (!v.now.on && p) begin(v.now, *p, song);
			if (v.now.on) v.now.step = float((envelope(v.now.p, song + 1) - v.now.env) / spt);
		}
	}
};

}  // namespace appeng
