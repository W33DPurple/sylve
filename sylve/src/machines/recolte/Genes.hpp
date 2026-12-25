#pragma once
// RECOLTE, SOURCE 2/2 GENES: a take played as the Make Noise / soundhack
// Morphagene plays its reel. Pure C++17, no Rack header, nothing allocated
// (tests/moteurs/genes.cpp; ref/moteurs/morphagene/SOURCES.md).
//
//   SPLICE    a mark made while it records (or later): the take is cut there.
//             Organize picks the splice; the change comes at the next gene.
//   GENE SIZE all the way down = the whole splice; up = a shorter and shorter
//             piece of it
//   SLIDE     where in the splice the gene starts
//   MORPH     down = a hole after each gene; then the genes touch, overlap,
//             four at once at two o'clock; the last part throws them in the
//             stereo field and in pitch
//   V.SPEED   middle = stopped; right = forward, left = backwards, from -26 to
//             +12 semitones each way: the hand goes through zero
//
// Documented: the above (review of Sound on Sound; the maker's page). (est.):
// the width of the hole (30 % of a gene), the shortest gene (5 ms), the
// windows, where in the travel the genes touch (0.2), the pitches thrown (an
// octave or a fifth up, an octave down), the width of the stop.
#include <cmath>
#include <cstdlib>
#include <cstdint>

namespace genes {

constexpr int kSplicesMax = 100;      // marks a take keeps: a reel's splices, as the maker says
constexpr float kSpeedOne = 0.85f;    // V.SPEED at the take's own speed, forward
constexpr float kTouch = 0.2f;        // MORPH where the genes touch (est.)
constexpr float kFour = 0.7f;         // MORPH at two o'clock (300 degrees of travel): four genes
constexpr double kShortest = 0.005;   // seconds (est.)
constexpr double kEdge = 0.004;       // the seam, seconds (est.)

/// V.SPEED 0..1 -> times the take's own speed, signed; 0 in the middle.
inline double speedOf(float v) {
	if (std::fabs(v - kSpeedOne) < 0.006f)
		return 1.0;
	if (std::fabs(v - (1.f - kSpeedOne)) < 0.006f)
		return -1.0;
	const double b = 2.0 * v - 1.0, a = std::fmin(1.0, std::fabs(b));
	const double low = std::pow(2.0, -26.0 / 12.0);
	const double s = a < 0.05 ? a / 0.05 * low : std::pow(2.0, (-26.0 + 38.0 * (a - 0.05) / 0.95) / 12.0);
	return b < 0.0 ? -s : s;
}
/// GENE 0..1 -> its length in frames, of a splice of `whole` frames.
inline double sizeOf(float v, double whole, double rate) {
	const double least = std::fmin(whole, kShortest * rate);
	if (v <= 0.004f || whole <= least)
		return whole;
	return whole * std::pow(least / whole, static_cast<double>(v > 1.f ? 1.f : v));
}
/// MORPH -> how many genes sound at once (under 1: with a hole between them).
inline double overlapOf(float m) {
	if (m < kTouch)
		return 1.0 / (1.0 + 0.3 * (1.0 - m / kTouch));
	return m < kFour ? 1.0 + 3.0 * (m - kTouch) / (kFour - kTouch) : 4.0;
}

// SHIFT (ref/moteurs/phonogene, ref/moteurs/nebulae): where the genes start moves by itself.
//   0          it stays where SLIDE put it: the Morphagene, to the sample
//   to 0.5     the Phonogene's GENE SHIFT: at each step of the clock, the next
//              gene in the order they were recorded; it starts there and then
//   past 0.5   the Nebulae's SPEED: the place runs through the splice at its own
//              pace, whatever V.SPEED does to the pitch; at the very start of
//              that half it is frozen where it stands (est.: the pace of 0 .. x2)
constexpr int kShiftClocks = 6;
constexpr double kShiftBeats[kShiftClocks] = {0.125, 0.25, 0.5, 1.0, 2.0, 4.0};
constexpr const char* kShiftNames[kShiftClocks] = {"1/32", "1/16", "1/8", "1/4", "1/2", "1 bar"};
/// The clock SHIFT takes (-1: none).
inline int shiftClock(float v) {
	if (!(v > 0.02f) || v > 0.5f)
		return -1;
	const int k = static_cast<int>((v - 0.02f) / 0.48f * kShiftClocks);
	return k < kShiftClocks ? k : kShiftClocks - 1;
}
/// The pace of the place, times the take's own (0: frozen; -1: not that half).
inline double scanOf(float v) {
	if (!(v > 0.5f))
		return -1.0;
	const double u = (v - 0.5) / 0.5;
	if (u < 0.08)
		return 0.0;
	if (std::fabs(u - 0.85) < 0.012)
		return 1.0;
	return std::pow(2.0, -4.0 + 5.0 * (u - 0.08) / 0.92);  // 1/16 .. 2
}

struct Player {
	static constexpr int kGenes = 6;
	/// SHIFT: how far past SLIDE the next gene starts, frames, and the order to start it now.
	double walked = 0.0;
	bool now = false;
	/// One step of the clock: the gene after this one.
	void shiftGene() {
		walked += len > 0.0 ? len : 0.0;
		now = true;
	}
	struct Gene {
		bool on = false;
		double at = 0.0, len = 0.0, p = 0.0;  // its first frame, its length, where it is in it
		double pitch = 1.0;                   // thrown by MORPH
		float gl = 1.f, gr = 1.f, fade = 1.f;
		bool leaving = false, first = false;  // first: nothing before it to fade from
	};
	Gene g[kGenes];
	double left = 0.0;  // frames of the take to the next gene
	uint32_t rng = 0x6D2B79F5u;
	bool started = false;
	// The powers of the laws, worked out again only when what they read moves.
	float szAt = -1.f, moAt = -1.f, spAt = -1.f, level = 1.f;
	double whAt = 0.0, rtAt = 0.0, len = 0.0, over = 1.0, sp = 0.0;
	double speedFor(float v) {
		if (v != spAt) {
			spAt = v;
			sp = speedOf(v);
		}
		return sp;
	}

	void reset() {
		for (Gene& x : g)
			x.on = false;
		left = 0.0;
		started = false;
		walked = 0.0;
		now = false;
	}
	float unit() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) / 16777216.f;
	}
	int sounding() const {
		int n = 0;
		for (const Gene& x : g)
			n += x.on ? 1 : 0;
		return n;
	}
	/// One sample. The splice is [from, to) in frames of the take; `speed` =
	/// frames a sample, signed; `rate` = the take's, `sr` = the one heard.
	/// `read(double frame, float& l, float& r)`.
	template <class Read>
	void sample(const Read& read, double from, double to, float size, float slide, float morph, double speed, double rate, double sr, float& l, float& r) {
		l = r = 0.f;
		const double whole = std::fmax(16.0, to - from), a = std::fabs(speed);
		if (size != szAt || whole != whAt || rate != rtAt) {
			szAt = size;
			whAt = whole;
			rtAt = rate;
			len = sizeOf(size, whole, rate);
		}
		if (morph != moAt) {
			moAt = morph;
			over = overlapOf(morph);
			// More than two at once add up (est.: between what alike and unlike genes need).
			level = over > 2.0 ? static_cast<float>(std::pow(2.0 / over, 0.43)) : 1.f;
		}
		const double edge = std::fmax(4.0, std::fmin(kEdge * rate, 0.25 * len));
		// The seam grows with the overlap: two windows always sum to one until
		// two genes sound; past it they add up (levelled below).
		const double hop = over < 1.0 ? len / over : std::fmin(len / over, len - edge);
		const double seam = over < 1.0 ? edge : std::fmin(len - hop, 0.5 * len);
		left -= a;
		if (now) {  // (SHIFT) the clock: this gene ends in 4 ms, the next one starts
			now = false;
			if (a > 0.0) {
				left = 0.0;
				for (Gene& x : g)
					x.leaving = x.leaving || x.on;
			}
		}
		if (!started || left <= 0.0) {
			Gene* n = nullptr;
			for (Gene& x : g)
				if (!x.on) {
					n = &x;
					break;
				}
			left = left < -hop ? hop : left + hop;
			if (left <= 0.0)
				left = hop;
			if (n) {
				*n = Gene();
				n->on = true;
				n->first = !started;
				n->len = len;
				n->at = from + (slide < 0.f ? 0.f : (slide > 1.f ? 1.f : slide)) * (whole - len);
				if (walked != 0.0) {  // (SHIFT) from there on, round the splice
					const double room = whole - len;
					double w = n->at - from + walked;
					if (w > room + 0.5) {
						const double back = room > 1.0 ? std::floor(w / (room + 1.0)) * (room + 1.0) : w;
						w -= back;
						walked -= back;
					}
					n->at = from + (w < 0.0 ? 0.0 : (w > room ? room : w));
				}
				n->p = speed >= 0.0 ? 0.0 : len;
				const float wild = morph <= kFour ? 0.f : (morph - kFour) / (1.f - kFour);
				if (wild > 0.f) {
					const float pan = (2.f * unit() - 1.f) * std::fmin(1.f, wild * 1.5f);
					n->gl = std::sqrt(1.f - pan);
					n->gr = std::sqrt(1.f + pan);
					if (unit() < 0.6f * wild) {
						const float u = unit();
						n->pitch = u < 0.5f ? 2.0 : (u < 0.8f ? 1.4983070768766815 : 0.5);
					}
				}
			}
			started = true;
		}
		for (Gene& x : g) {
			if (!x.on)
				continue;
			if (x.len > len * 1.5 + edge)  // GENE turned down: the long one goes now
				x.leaving = true;
			const double e = std::fmin(seam, 0.5 * x.len);
			const double done = speed >= 0.0 ? x.p : x.len - x.p;
			const double in = std::fmin(done / (x.first ? std::fmin(edge, e) : e), (x.len - done) / e);
			const float w = static_cast<float>(in <= 0.0 ? 0.0 : (in >= 1.0 ? 1.0 : in)) * x.fade;
			if (w > 0.f) {
				float p, q;
				read(x.at + x.p, p, q);
				l += p * w * x.gl;
				r += q * w * x.gr;
			}
			x.p += speed * x.pitch;
			if (x.leaving && (x.fade -= static_cast<float>(1.0 / (0.004 * sr))) <= 0.f)
				x.on = false;
			if ((speed >= 0.0 && x.p >= x.len) || (speed < 0.0 && x.p <= 0.0))
				x.on = false;
		}
		// Stopped: the tape gives nothing (a held value is no sound), and no step on the way.
		const double still = a / (0.03 * rate / sr);
		const float g0 = still < 1.0 ? level * static_cast<float>(still) : level;
		l *= g0;
		r *= g0;
	}
};

/// The marks of a take, by its number (Take::gen): they follow it when it
/// changes track, goes to the Undo and comes back.
struct Marks {
	uint32_t gen = 0;
	int n = 0;
	int at[kSplicesMax] = {};
	/// In order, 5 ms apart at least (240 frames). False: full, or too near one.
	bool add(int frame, int frames) {
		if (n >= kSplicesMax || frame < 240 || frame > frames - 240)
			return false;
		int i = 0;
		while (i < n && at[i] < frame)
			i++;
		if ((i > 0 && frame - at[i - 1] < 240) || (i < n && at[i] - frame < 240))
			return false;
		for (int j = n; j > i; j--)
			at[j] = at[j - 1];
		at[i] = frame;
		n++;
		return true;
	}
	/// The mark nearest `frame` goes.
	bool removeNear(int frame) {
		if (n <= 0)
			return false;
		int best = 0;
		for (int i = 1; i < n; i++)
			if (std::abs(at[i] - frame) < std::abs(at[best] - frame))
				best = i;
		for (int i = best; i + 1 < n; i++)
			at[i] = at[i + 1];
		n--;
		return true;
	}
};

}  // namespace genes
