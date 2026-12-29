#pragma once
// (lot 2512, circuits) SPELL: a talking chip by linear prediction, in the manner of
// the TMS5100 of the Speak & Spell (ref/moteurs/spell/SOURCES.md). Pure C++17; the
// book of words is made once (warm(), out of the audio thread), then nothing is
// allocated nor locked.
//
// Documented: frames of 200 samples (25 ms at 8 kHz), an energy, a pitch and ten
// reflection coefficients each; eight steps of interpolation a frame; a lattice of
// ten poles for the voiced frames, struck by a stored pulse (the "chirp"), of four
// for the others, fed by a shift-register noise; a repeat bit.
// (est.): the widths of the codes are those everyone gives for the family (energy 4
// bits; K1 K2 5, K3 to K7 4, K8 to K10 3), our copy of the data manual is a scan we
// did not read them in; the steps inside a code are ours (even on the arc sine), so
// is the pulse (a chirp falling from 2 kHz) and the 8-bit output.
//
// NO ROM, NO LIST OF TEXAS INSTRUMENTS: the words are those of SOURCE
// (canopee/Voix.hpp), said by its formant voice, then analysed here (Levinson-Durbin)
// and coded: what is heard is the coding.
// Ours: the pitch is the note's, to the fraction of a sample (the chip counts whole
// samples); CLOCK moves the formants and leaves the pitch; BEND upsets the codes as a
// finger on the board does (bits turned over, the address lost, a frame said again).
#include "Paroles.hpp"
#include <vector>

namespace moteurs {
namespace lpc {

constexpr int kPoles = 10, kFrames = 64;
constexpr int kBits[kPoles] = {5, 5, 4, 4, 4, 4, 4, 3, 3, 3};

struct Frame {
	uint8_t e = 0;       // 0 silence .. 15
	uint8_t voiced = 0;
	uint8_t k[kPoles] = {};
};
struct Word {
	Frame f[kFrames];
	uint8_t count = 0, hold = 0;  // `hold`: the frame a note stays on (the loudest)
	uint8_t vowel = 0;           // (lot 21) the same for a syllable sung whole: the middle of its stressed vowel
};
/// A code to its coefficient, in `bits` bits, even on the arc sine.
inline float decode(int code, int bits) {
	const float x = (static_cast<float>(code) + 0.5f) / static_cast<float>(1 << bits) * 2.f - 1.f;
	return 0.985f * std::sin(1.5707963f * x);
}
inline int encode(float k, int bits) {
	const float x = std::asin(clampf(k / 0.985f, -1.f, 1.f)) * (1.f / 1.5707963f);
	const int n = 1 << bits, c = static_cast<int>((x + 1.f) * 0.5f * static_cast<float>(n));
	return c < 0 ? 0 : (c >= n ? n - 1 : c);
}
inline float energyOf(int e) { return e <= 0 ? 0.f : 0.03f * pow2(0.36f * static_cast<float>(e)); }  // 2.2 dB a step

/// (lot 21) `u` said by the formant voice, analysed and coded: allocates (never the audio thread).
inline void analyse(const voix::Unit& u, Word& o) {
	constexpr int kN = 200, kWin = 300;
	std::vector<float> x;
	std::vector<uint8_t> v;
	float win[kWin];
	for (int i = 0; i < kWin; i++)
		win[i] = 0.54f - 0.46f * std::cos(6.2831853f * static_cast<float>(i) / (kWin - 1));
	voix::Talker t;
	t.setSampleRate(8000.f);
	t.pitchHz = 100.f;
	t.buzz = 0.9f;
	t.say(u);
	x.assign(kWin / 2, 0.f);
	v.assign(kWin / 2, 0);
	size_t sungFrom = 0, sungTo = 0;  // the vowel a note stays on
	while (t.busy() && x.size() < static_cast<size_t>(kFrames * kN)) {
		x.push_back(t.next());
		v.push_back(t.av > 0.25f * (t.ah + t.af) + 0.05f ? 1 : 0);
		if (t.segAt == t.sungAt) {
			sungFrom = sungFrom ? sungFrom : x.size();
			sungTo = x.size();
		}
	}
	x.resize(x.size() + kWin, 0.f);
	v.resize(x.size(), 0);
	const int frames = std::min(kFrames - 1, static_cast<int>(x.size() - kWin) / kN + 1);
	double g[kFrames] = {}, top = 1e-9;
	for (int f = 0; f < frames; f++) {
		double r[kPoles + 1] = {}, a[kPoles + 1] = {1.}, k[kPoles] = {}, e;
		const float* p = &x[static_cast<size_t>(f * kN)];
		for (int l = 0; l <= kPoles; l++) {
			for (int i = l; i < kWin; i++)
				r[l] += static_cast<double>(p[i] * win[i]) * p[i - l] * win[i - l];
			const double w = 6.2831853 * 45. / 8000. * l;  // the lines spread 45 Hz: no peak on a harmonic of the talker
			r[l] *= std::exp(-0.5 * w * w);
		}
		e = r[0] = r[0] * 1.0002 + 1e-9;
		for (int m = 1; m <= kPoles; m++) {
			double c = r[m];
			for (int j = 1; j < m; j++)
				c += a[j] * r[m - j];
			k[m - 1] = -c / e;
			double b[kPoles + 1];
			std::copy(a, a + kPoles + 1, b);
			for (int j = 1; j < m; j++)
				a[j] = b[j] + k[m - 1] * b[m - j];
			a[m] = k[m - 1];
			e *= 1. - k[m - 1] * k[m - 1];
		}
		int said = 0;
		for (int i = 50; i < 250; i++)
			said += v[static_cast<size_t>(f * kN + i)];
		o.f[f].voiced = said > 100;
		for (int m = 0; m < kPoles; m++)
			o.f[f].k[m] = static_cast<uint8_t>(encode(static_cast<float>(k[m]), kBits[m]));
		g[f] = r[0] > 1e-4 ? std::sqrt(e) : 0.;
		if (o.f[f].voiced)
			top = std::max(top, g[f]);
	}
	o.count = static_cast<uint8_t>(frames);
	int best = 0;
	for (int f = 0; f < frames; f++) {
		const float u1 = static_cast<float>(g[f] / top);
		int c = u1 < 0.02f ? 0 : 1;
		while (c && c < 14 && energyOf(c) < u1)
			c++;
		o.f[f].e = static_cast<uint8_t>(c);
		if (o.f[f].voiced && c >= 9 && c + (f > best ? 2 : 0) >= o.f[best].e)
			best = f;
	}
	o.hold = static_cast<uint8_t>(best);
	const int mid = static_cast<int>((sungFrom + sungTo) / 2) / kN;
	o.vowel = static_cast<uint8_t>(sungFrom && mid < frames && o.f[mid].voiced ? mid : best);
}
struct Book {
	Word w[voix::kUnitMax];
	int count = 0;
	Book() {
		const voix::Dictionary& d = voix::Dictionary::get();
		count = d.unitCount;
		for (int n = 0; n < count; n++)
			analyse(d.unit[n], w[n]);
	}
	static const Book& get() {
		static const Book b;
		return b;
	}
};
inline void warm() { Book::get(); }

/// The pulse, 48 samples of 8 kHz.
struct Chirp {
	float x[50] = {};
	Chirp() {
		float s = 0.f;
		for (int i = 1; i < 48; i++) {
			const float t = static_cast<float>(i);
			x[i] = std::sin(6.2831853f * t * (0.25f - 0.0024f * t)) * std::exp(-t / 9.f);
			s += x[i];
		}
		for (int i = 1; i < 48; i++)
			x[i] -= s / 47.f * (1.f - std::fabs(static_cast<float>(i) - 24.f) / 24.f) * 2.f;
	}
};

struct Speaker {
	// what the caller sets; the names of voix::Talker, so that SOURCE plays either
	float pitchHz = 110.f, rate = 1.f, shift = 1.f, buzz = 0.5f, whisper = 0.f;
	bool frozen = false, sing = false;
	bool whole = false;  // (lot 21) sung from its first consonant, its end said when `sing` goes (SOURCE)
	float bend = 0.f;
	int rough = 0;  // bits taken from each coefficient, 0..3
	float sr = 48000.f;
	const Book* book = nullptr;
	const Chirp* chirp = nullptr;
	const Word* cur = nullptr;  // (lot 21) the word said: one of the book, or `own`
	Word own;
	int word = 0, at = 0, step = 0, said = 0;
	bool talking = false;
	float part = 0.f, clock = 0.f, since = 1e6f, y1 = 0.f, y2 = 0.f, lp = 0.f, kLp = 0.5f, kGain = 0.05f;
	float k[kPoles] = {}, kTo[kPoles] = {}, b[kPoles + 1] = {}, gain = 0.f, gTo = 0.f, vo = 0.f, vTo = 0.f;
	Rng rng;
	void setSampleRate(float s) {
		sr = s;
		kLp = 1.f - std::exp(-6.2831853f * 5200.f / s);
		book = &Book::get();
		static const Chirp c;
		chirp = &c;
		reset();
	}
	void reset() {
		talking = false;
		std::fill(b, b + kPoles + 1, 0.f);
		std::fill(k, k + kPoles, 0.f);
		std::fill(kTo, kTo + kPoles, 0.f);
		gain = gTo = y1 = y2 = lp = part = clock = 0.f;
		since = 1e6f;
		at = step = said = 0;
		rng.s = 0x7153u;
	}
	bool busy() const { return talking; }
	float inflection() const { return cur && talking ? 2.f - 5.f * static_cast<float>(at) / static_cast<float>(std::max<int>(1, cur->count)) : -3.f; }
	void say(int n) {
		if (!book)
			return;
		word = n < 0 ? 0 : (n >= book->count ? 0 : n);
		cur = &book->w[word];
		begin();
	}
	/// (lot 21) A word that is not in the book (copied: its owner may change it).
	void say(const Word& w) {
		own = w;
		cur = &own;
		word = voix::kUnitMax;
		begin();
	}
	void again() {
		if (cur)
			begin();
	}
	int holdAt() const { return whole ? cur->vowel : cur->hold; }
	void begin() {
		at = sing && !whole ? std::max(0, cur->hold - 2) : 0;  // sung, the vowel is there within 50 ms
		step = 0;
		part = 0.f;
		talking = true;
		said++;
		rng.s = 0x9E3779B9u ^ static_cast<uint32_t>(word * 7919 + 1);  // a word bent is bent alike each time
		target();
	}
	/// The frame `at` read, bent or not.
	void target() {
		const Word& w = *cur;
		Frame f = w.f[at];
		if (bend > 0.001f && rng.uni() < 0.75f * bend) {
			const float what = rng.uni();
			if (what < 0.45f)
				for (int i = 0; i < 1 + static_cast<int>(3.f * bend); i++) {
					const int m = static_cast<int>(rng.uni() * 7.99f);
					f.k[m] = static_cast<uint8_t>(f.k[m] ^ 1u << static_cast<int>(rng.uni() * (static_cast<float>(kBits[m]) - 0.01f)));
				}
			else if (what < 0.7f) {  // the address lost: a frame of another word
				const Word& o = book->w[static_cast<int>(rng.uni() * static_cast<float>(voix::kWordCount) * 0.9999f)];
				f = o.f[static_cast<int>(rng.uni() * static_cast<float>(o.count) * 0.9999f)];
			}
			else if (what < 0.88f)
				at = std::max(0, at - 1 - static_cast<int>(rng.uni() * 3.99f));  // said again
			else
				f.voiced = !f.voiced;
			if (f.e < 8)
				f.e = 9;
		}
		for (int m = 0; m < kPoles; m++) {
			const int bits = std::max(2, kBits[m] - rough), c = f.k[m] >> (kBits[m] - bits);
			kTo[m] = f.voiced || m < 4 ? decode(c, bits) : 0.f;
		}
		gTo = energyOf(f.e);
		// (lot 21) As the chip: from a silence, and from a voice to a breath or back, the frame is there at once.
		// Drawn out over 25 ms, a T was a vowel that fades.
		if (f.voiced != (vo > 0.5f) || gain < 0.02f) {
			std::copy(kTo, kTo + kPoles, k);
			vo = f.voiced;
		}
		vTo = f.voiced;
	}
	/// One sample of the chip.
	float chip(float fi) {
		if (talking && !(frozen && at >= holdAt())) {  // frozen: it goes to the vowel, then holds
			part += rate * 40.f / fi * 8.f;  // eight steps a frame, forty frames a second
			while (part >= 1.f) {
				part -= 1.f;
				if (++step >= 8) {
					step = 0;
					const Word& w = *cur;
					const int stay = holdAt();
					if (sing && at == stay && bend < 0.001f)
						continue;
					if (sing && at >= stay)
						at = std::max(0, stay - (bend > 0.001f ? 3 : 0));
					else if (++at >= w.count) {
						talking = false;
						at = w.count - 1;
						gTo = 0.f;
						break;
					}
					target();
				}
				const float c = 1.f / static_cast<float>(8 - step);
				for (int m = 0; m < kPoles; m++)
					k[m] += c * (kTo[m] - k[m]);
				vo += c * (vTo - vo);
			}
		}
		gain += 0.02f * ((talking ? gTo : 0.f) - gain);
		if (gain < 1e-5f) {
			gain = 0.f;
			if (!talking) {
				float s = 0.f;
				for (float& z : b)
					s += std::fabs(z *= 0.98f);
				if (s < 1e-6f)
					std::fill(b, b + kPoles + 1, 0.f);
			}
		}
		// the pulse, started between two samples: the note is right
		const float period = std::max(4.f, fi / std::max(8.f, pitchHz));
		since += 1.f;
		if (since >= period)
			since = since < 2.f * period ? since - period : 0.f;
		const float len = 0.4f + 0.53f * buzz, t = since / len;
		float pulse = 0.f;
		if (t < 48.f) {
			const int i = static_cast<int>(t);
			pulse = mixf(chirp->x[i], chirp->x[i + 1], t - static_cast<float>(i));
		}
		const float v = clampf(vo * (1.f - whisper), 0.f, 1.f);
		const float noise = rng.next() & 0x10000u ? 1.f : -1.f;
		float u = gain * (v * pulse * 0.74f * std::sqrt(period) + (1.f - v) * noise * 0.6f);
		for (int m = kPoles - 1; m >= 0; m--) {
			u -= k[m] * b[m];
			b[m + 1] = b[m] + k[m] * u;
		}
		b[0] = u;
		if (!(std::fabs(u) < 1e4f)) {
			std::fill(b, b + kPoles + 1, 0.f);
			u = 0.f;
		}
		return std::round(softClip(0.16f * u) * 127.f) * (1.f / 127.f);
	}
	/// One sample of the machine, about 0.4 RMS.
	float next() {
		const float fi = 8000.f * clampf(shift, 0.4f, 2.2f);
		clock += fi / sr;
		while (clock >= 1.f) {
			clock -= 1.f;
			y2 = y1;
			y1 = chip(fi);
		}
		lp += kLp * (mixf(y2, y1, std::min(1.f, 1.6f * clock)) - lp);
		if (std::fabs(lp) < 1e-9f)
			lp = 0.f;
		return 2.05f * lp;
	}
};

struct Source : paroles::Voice<Speaker> {
	/// One sample, about +-4 V. `tone` 0..1 the clock (an octave each way), `bend`, `speed`,
	/// `breath`, `buzz` 0..1, `rough` 0..3.
	float process(float hz, float tone, float bend, int phrase, int read, float speed, float breath, int rough, float buzz) {
		chip.pitchHz = hz;
		chip.shift = pow2(2.f * clampf(tone, 0.f, 1.f) - 1.f);
		chip.bend = clampf(bend, 0.f, 1.f);
		chip.rate = paroles::speedOf(speed);
		chip.whisper = breath;
		chip.rough = rough;
		chip.buzz = buzz;
		return 5.f * run(phrase, read);
	}
};

}  // namespace lpc
}  // namespace moteurs
