#pragma once
// (lot 2512, circuits) SAM: a voice made of three waves and four bits, in the manner
// of the Software Automatic Mouth of the Commodore 64 (1982). Pure C++17, nothing
// allocated.
//
// THE LICENCE: the program is not free, and the C version made from it says it "cannot"
// be put under any (its own page; ref/moteurs/sam/SOURCES.md). So nothing is taken
// from either, no table, no phoneme, no rule of spelling: only the principle, as that
// page writes it, A = A1 sin(f1 t) + A2 sin(f2 t) + A3 rect(f3 t), looked up in
// tables and written to the volume register of the SID, four bits; pitch, speed,
// mouth and throat to set. The words, the formants and the times are SOURCE's
// (canopee/Voix.hpp).
// (est.): the three waves start again at each turn of the voice (it is what gives the
// pitch), the hiss is one bit of noise, the rate of the loop 11 kHz, the levels.
// Ours: the voice turns at the note, to the fraction of a sample.
#include "Paroles.hpp"

namespace moteurs {
namespace sam {

constexpr float kLoop = 11025.f;

struct Speaker {
	// what the caller sets; the names of voix::Talker
	float pitchHz = 110.f, rate = 1.f, shift = 1.f, buzz = 0.5f, whisper = 0.f;
	bool frozen = false, sing = false;
	bool whole = false;  // (lot 21) as Lpc.hpp: held on the vowel of the syllable, its end said when `sing` goes
	float mouth = 1.f, throat = 1.f, bend = 0.f;
	int bits = 4;
	voix::Talker book;  // its segments only: it is never run
	float sr = 48000.f, k2 = 0.02f;
	int at = 0, hold = 0;
	bool talking = false;
	float pos = 0.f, clock = 0.f, ph = 0.f, y1 = 0.f, y2 = 0.f, lp = 0.f, kLp = 0.5f, nPh = 0.f, hiss = 1.f, mul = 1.f;
	float f[3] = {500.f, 1500.f, 2500.f}, t[3] = {}, av = 0.f, ah = 0.f, af = 0.f, ff = 4000.f;
	bool skip = false;
	float ring = 1.f;
	static constexpr float kRing = 1.f - 160.f / kLoop;  // 160 a second
	DcBlock dc;
	Rng rng;
	void setSampleRate(float s) {
		sr = s;
		kLp = 1.f - std::exp(-6.2831853f * 6500.f / s);
		dc.setSampleRate(s);
		book.setSampleRate(kLoop);
		reset();
	}
	void reset() {
		talking = skip = false;
		at = hold = 0;
		pos = clock = ph = y1 = y2 = lp = nPh = av = ah = af = 0.f;
		mul = 1.f;
		dc.reset();
		rng.s = 0x5A3u;
	}
	bool busy() const { return talking; }
	float inflection() const { return talking && book.segCount ? 2.f - 5.f * static_cast<float>(at) / static_cast<float>(book.segCount) : -3.f; }
	void say(int n) {
		book.rate = 1.f;
		book.say(n);
		begin(n);
	}
	/// (lot 21) Any unit.
	void say(const voix::Unit& u) {
		book.rate = 1.f;
		book.say(u);
		begin(voix::kUnitMax);
	}
	void again() {
		book.rate = 1.f;
		book.again();
		begin(saidNow);
	}
	int saidNow = 0;
	void begin(int n) {
		saidNow = n;
		at = 0;
		pos = 0.f;
		talking = book.segCount > 0;
		hold = 0;
		for (int i = 0; i < book.segCount; i++)
			if (book.seg[i].av > 0.9f)
				hold = i;
		if (whole)
			hold = book.sungAt;
		rng.s = 0x9E3779B9u ^ static_cast<uint32_t>(n * 7919 + 1);
		mul = 1.f;
	}
	void advance() {
		if (!talking || (frozen && at >= hold) || (sing && at == hold && pos > 0.5f * book.seg[at].len && bend < 0.001f))
			return;
		pos += rate;
		if (pos < book.seg[at].len)
			return;
		pos = 0.f;
		if (sing && at == hold)
			at = std::max(0, at - 1 - (bend > 0.5f ? 1 : 0));  // bent: it stutters
		else if (++at >= book.segCount) {
			at = book.segCount - 1;
			talking = false;
			return;
		}
		// BEND: a wrong number in a table, a segment said twice or left out
		mul = 1.f;
		if (bend > 0.001f && rng.uni() < 0.8f * bend) {
			const float w = rng.uni();
			if (w < 0.7f)
				mul = pow2((rng.uni() * 2.f - 1.f) * (0.5f + 1.2f * bend));
			else if (w < 0.85f)
				at = std::max(0, at - 1);
			else if (at < hold)
				at++;
		}
	}
	float loop() {
		advance();
		const voix::Segment& s = book.seg[at];
		const bool on = talking;
		const float w = clampf(whisper, 0.f, 1.f), kF = std::min(1.f, 1000.f / (s.tau * kLoop)), kA = s.glideFast ? 0.1f : 0.018f;
		for (int i = 0; i < 3; i++)
			f[i] += kF * (s.f[i] - f[i]);
		ff += 0.02f * (s.ff - ff);
		av += kA * ((on ? s.av * (1.f - w) : 0.f) - av);
		ah += kA * ((on ? s.ah + 0.7f * s.av * w : 0.f) - ah);
		af += kA * ((on ? s.af : 0.f) - af);
		if (!on && av + ah + af < 1e-4f) {
			av = ah = af = 0.f;
			return 0.f;
		}
		const float inc = std::min(0.4f, pitchHz / kLoop);
		ph += inc;
		if (ph >= 1.f) {
			ph -= 1.f;
			for (float& x : t)
				x = 0.f;
			ring = 1.f;
		}
		const float since = ph / inc * (1.f / kLoop) * shift * mul;  // seconds since the turn began, the formants' own
		const float p1 = since * f[0] * mouth, p2 = since * f[1] * throat, p3 = since * f[2] * throat;
		auto four = [](float x) { return std::round(clampf(x, 0.f, 1.f) * 15.f) * (1.f / 15.f); };
		// the vowels of a small F1 are louder in it, those of a large one spread
		const float a1 = four(av), a2 = four(av * clampf(1.25f - f[1] * 0.0002f, 0.4f, 0.95f)), a3 = four(av * (0.18f + 0.35f * buzz));
		// (lot 21) The high ones die out within the turn, as a mouth's do: started again at full, they hid the consonants.
		ring *= kRing;
		float y = a1 * std::sqrt(ring) * sin1(p1) + ring * (a2 * sin1(p2) + a3 * (wrap01(p3) < 0.5f ? 1.f : -1.f));
		nPh += std::min(1.f, (af > ah ? ff * 2.2f : 5200.f) / kLoop);
		if (nPh >= 1.f) {
			nPh -= 1.f;
			hiss = rng.next() & 0x10000u ? 1.f : -1.f;
		}
		y += hiss * (0.5f * four(af) + (0.6f + 0.7f * w) * four(ah));
		if (bits <= 1)  // one bit: up, down, or nothing
			return y > 0.08f ? 0.5f : y < -0.08f ? -0.5f : 0.f;
		const float q = static_cast<float>((1 << (bits < 1 ? 1 : bits)) - 1) * 0.5f;
		return (std::floor(clampf((bits == 2 ? 0.6f : 0.42f) * y, -1.f, 1.f) * q + 0.5f)) / q;
	}
	/// One sample of the machine, about 0.4 RMS.
	float next() {
		clock += kLoop / sr;
		while (clock >= 1.f) {
			clock -= 1.f;
			y2 = y1;
			y1 = loop();
		}
		lp += kLp * (mixf(y2, y1, std::min(1.f, 2.f * clock)) - lp);
		if (std::fabs(lp) < 1e-9f)
			lp = 0.f;
		return 1.65f * dc.process(lp);
	}
};

struct Source : paroles::Voice<Speaker> {
	/// One sample, about +-4 V. `mouth`, `throat` 0..1 (half to 1.7 times), `bits` 1..6.
	float process(float hz, float mouth, float throat, int phrase, int read, float speed, int bits, float bend, float breath) {
		chip.pitchHz = hz;
		chip.mouth = pow2(1.6f * clampf(mouth, 0.f, 1.f) - 0.8f);
		chip.throat = pow2(1.6f * clampf(throat, 0.f, 1.f) - 0.8f);
		chip.rate = paroles::speedOf(speed);
		chip.bits = bits;
		chip.bend = clampf(bend, 0.f, 1.f);
		chip.whisper = breath;
		return 5.f * run(phrase, read);
	}
};

}  // namespace sam
}  // namespace moteurs
