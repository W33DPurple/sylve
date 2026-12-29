#pragma once
// GRAINE: the voices. Pure C++17, no Rack header, nothing allocated, locked
// or freed on the audio thread (tests/test_lot1212_graine_*.cpp).
//
// Sixteen voices share the eight slots. A voice plays a region of its slot's
// file (SlotBuf, Bank.hpp) at the file's own rate through a 4-point
// interpolation, then its filter (a 2-pole low pass whose envelope muffles
// the sound after the hit, a low cut), drive, crush, its envelope (ATTACK,
// HOLD on the tempo, DECAY) and its pan.
//
//   ONE       the region START..END once (BOUCLE pad mode: looped); the 16
//             pads = 16 cue points in it (the attacks, equal parts, the beat)
//   BOUCLE    the file on the tempo of Core: VARI (its speed: the pitch
//             follows) or STRETCH (RECOLTE's breakcut::Stretch: its hits
//             on the tempo, its pitch kept, TUNE free); the head is put back
//             on the bars of Core at every tick (syncTick): a loop of 150
//             BPM at 145 never drifts
//   TRANCHES  the slices (K_SLICES of them, cut by K_CUT)
//   NOTES     the region played in Core's key, polyphonic (8), GLIDE
//
// Mono per slot (but NOTES): a new hit fades the slot's voice before (3 ms).
// CHOKE: a hit fades the voices of the other slots of its group. Asleep (no
// voice, no event waiting): process() returns at once.
//
// (lot 1212, graine2) The same shaping as the other machines, by slot, from
// the pieces they use (nothing new):
//   DRIVE TYPE  SOFT = the tanh of before on each voice; the others the
//               types of core/Drive.hpp, on each voice where the tanh was
//   SLOT CHAIN  the sound of a slot's voices (after their envelope and pan)
//               through FORET's TrackChain (foret/Fx.hpp), one a side: the
//               filter TYPE (FORET's fourteen kinds; the cutoff, RESO and the
//               envelope that muffles read from the slot's youngest voice),
//               DOWNSMP (virusb's rate reducer, after GRAINE's own CRUSH: bits
//               then rate), the EQ (FORET's shelves, 200 Hz / 4 kHz, +/-15 dB)
//   INSERT      then the slot's core::Insert (A, and B right after it), as a
//               FORET track's: one place, before the sends
// At their defaults (TYPE GRAINE, DOWNSMP 0, EQ 0 dB, no insert) none of it
// runs and a slot sounds as before, to the bit (tests/test_lot1212_graine2_*).
// A slot whose chain has run stays awake while it rings (its insert's tails,
// a filter that sings), then sleeps after kSlotRest of silence.
#include "Bank.hpp"
#include "Params.hpp"
#include "../recolte/Stretch.hpp"
#include "Tones.hpp"  // (graine3) TONES, TEXTURE: the pitch kept
#include "../foret/Fx.hpp"        // (graine2) TrackChain: FORET's filters, destroy, EQ
#include "../../core/Insert.hpp"  // (graine2) the insert of each slot
#include "../../core/DuckLaw.hpp"
#include "../brume/arbhar/Laws.hpp"    // (graine3) GRAIN: the Arbhar of BRUME, its laws
#include "../brume/arbhar/Window.hpp"  // and its windows (square, Gauss, saw)

#include <cmath>
#include <limits>
#include <cstdint>

namespace graine {

/// (graine3) GRAIN's windows: BRUME's Arbhar table, made once (Surface() asks it
/// first, never the audio thread).
inline const arbhar::WindowTable& grainWindows() {
	static const arbhar::WindowTable t;
	return t;
}

/// (corr rythme, C11, E6) THE READ OF A HEAD FASTER THAN THE FILE (a step > 1
/// frame of the file per sample: TUNE up, BOUCLE VARI faster, a 48 kHz file
/// at 44.1): the 4-point Hermite of SlotBuf::read() let everything over the
/// new Nyquist fold back (15 kHz at +12: its image at 18 kHz at -1.8 dB). Here
/// the file is low-passed at the head's speed as it is read: a Kaiser-windowed
/// sinc (beta 6, about 64 dB of stop band) 12 zero crossings of the output a
/// side, cut at 0.42 of the output's rate (passes to 16 kHz at 48 kHz, stops
/// from 24.3 kHz: what folds lands over 23.7 kHz). Its cost grows with the
/// step (24 x step taps a side, two channels); a step <= 1 never comes here:
/// the read of before, to the bit.
struct BlKernel {
	static constexpr int kHalf = 12;      // zero crossings of the output, a side
	static constexpr int kOver = 512;     // table points per crossing
	static constexpr float kCut = 0.42f;  // of the output's rate
	float tab[kHalf * kOver + 2] = {};
	BlKernel() {
		const double beta = 6.0;
		auto i0 = [](double x) {
			double sum = 1.0, term = 1.0;
			for (int k = 1; k < 40; k++) {
				term *= (x / (2.0 * k)) * (x / (2.0 * k));
				sum += term;
			}
			return sum;
		};
		const double norm = i0(beta);
		for (int i = 0; i <= kHalf * kOver; i++) {
			const double u = static_cast<double>(i) / kOver;
			const double a = 2.0 * kCut * u;
			const double sinc = u == 0.0 ? 1.0 : std::sin(3.14159265358979 * a) / (3.14159265358979 * a);
			const double w = u / kHalf;
			const double win = i0(beta * std::sqrt(std::max(0.0, 1.0 - w * w))) / norm;
			tab[i] = static_cast<float>(2.0 * kCut * sinc * win);
		}
		tab[kHalf * kOver + 1] = 0.f;
	}
	/// The kernel at `u` output samples from its middle (0 past kHalf).
	float at(double u) const {
		u = std::fabs(u) * kOver;
		if (u >= kHalf * kOver)
			return 0.f;
		const int i = static_cast<int>(u);
		const float f = static_cast<float>(u - i);
		return tab[i] + (tab[i + 1] - tab[i]) * f;
	}
};
/// Made once (Engine() asks it first, never the audio thread).
inline const BlKernel& blKernel() {
	static const BlKernel k;
	return k;
}
/// Frame `pos` of `b` read by a head that moves `step` frames a sample
/// (|step| > 1): the sum of the frames under the kernel stretched by the step.
inline void blRead(const SlotBuf& b, double pos, double step, float& l, float& r) {
	if (!(pos >= 0.0) || pos >= b.frames) {
		l = r = 0.f;
		return;
	}
	const double st = std::fabs(step);
	const double inv = 1.0 / st;
	const double reach = BlKernel::kHalf * st;
	int lo = static_cast<int>(std::ceil(pos - reach)), hi = static_cast<int>(std::floor(pos + reach));
	const bool start = lo < 0;
	if (lo < 0)
		lo = 0;
	if (hi > b.frames - 1)
		hi = b.frames - 1;
	const BlKernel& k = blKernel();
	const int16_t* d = b.data.data();
	float sl = 0.f, sr = 0.f, all = 0.f;
	for (int j = lo; j <= hi; j++) {
		const float w = k.at((j - pos) * inv);
		all += w;
		sl += w * static_cast<float>(d[static_cast<size_t>(j) * 2]);
		sr += w * static_cast<float>(d[static_cast<size_t>(j) * 2 + 1]);
	}
	if (start) {  // (lot 20) before the file: its first frame, held (a file that starts at a height rang)
		sl += (static_cast<float>(st) - all) * d[0];
		sr += (static_cast<float>(st) - all) * d[1];
	}
	l = sl * static_cast<float>(inv);
	r = sr * static_cast<float>(inv);
}
/// The read of a voice's head: a sinc of 24 points at a step <= 1 (lot 20, Read.hpp), blRead() over.
inline void headRead(const SlotBuf& b, double pos, double step, float& l, float& r) {
	if (step > 1.0 || step < -1.0)
		blRead(b, pos, step, l, r);
	else
		b.read(pos, step, l, r);
}
/// (lot 20) Of two estimates of a step, the smaller; none when they do not agree on its side.
/// (Near each other they say the same, and it is `a`: a slow wave a little further on is not its step.)
inline float leastOf(float a, float b) { return a * b <= 0.f ? 0.f : (std::fabs(a) < 1.7f * std::fabs(b) ? a : b); }
/// (lot 20) THE SEAM of a loop [a, b) of the file: its end runs into what comes before its start
/// (5 ms), or, with nothing there, bends to where the start begins. The start is never touched:
/// its attack is whole at each turn. (Before: a dip of 3.5 ms at each turn, or, on the tempo, a
/// bare step: -14 dB of the sound.)
struct Seam {
	double a = -1.0, b = -1.0, xf = 0.0;
	bool pre = false;
	float dl = 0.f, dr = 0.f;
	void set(const SlotBuf& f, double from, double to) {
		if (a == from && b == to)
			return;
		a = from;
		b = to;
		const double len = to - from;
		xf = std::min(0.005 * f.rate, 0.2 * len);
		pre = from >= xf;
		dl = dr = 0.f;
		if (pre || len < 64.0)
			return;
		const int s = static_cast<int>(from), e = std::min(f.frames, static_cast<int>(to));
		if (e - s < 32)
			return;
		const int16_t* d = f.data.data();
		float* out[2] = {&dl, &dr};
		for (int c = 0; c < 2; c++) {
			auto at = [&](int i) { return static_cast<float>(d[static_cast<size_t>(i) * 2 + c]); };
			float in = 0.f, last = 0.f;
			for (int i = 0; i < 8; i++) {
				in += at(s + i) / 8.f;
				last += at(e - 1 - i) / 8.f;
			}
			*out[c] = leastOf(at(s) - (2.f * at(e - 1) - at(e - 2)), in - last);
		}
	}
	/// How far in the seam place `p` of the loop (0 .. b - a) is: 0 = not in it, 1 = its end.
	float in(double p) const {
		const double t = xf > 0.0 ? (p - (b - a - xf)) / xf : 0.0;
		if (t <= 0.0)
			return 0.f;
		return ease(static_cast<float>(t < 1.0 ? t : 1.0));
	}
};

/// (moteurs) One mono frame of the file, low-passed for a memory of one sample every `grid` frames.
inline float gridRead(const SlotBuf& b, double pos, double grid) {
	float l, r;
	headRead(b, pos, grid, l, r);
	return 0.5f * (l + r);
}
/// The cues of slot settings `s` on file `b`: `n` first frames into `at`
/// (at[n] = the end); the count found (at least 1). `n` = the slices
/// (TRANCHES) or kCues (the cue points of ONE / BOUCLE).
/// (graine3) `at` holds kSlicesMax + 1; THRESH passes by the attacks that rise less.
inline int computeCues(const SlotBuf& b, const Sound& s, int n, double* at, bool onTempo = false) {
	n = n < 1 ? 1 : (n > kSlicesMax ? kSlicesMax : n);
	double len = onTempo && b.loopFrames > 0.0 ? b.loopFrames : static_cast<double>(b.frames);
	double from = clamp01(s.k[K_START]) * len, to = clamp01(s.k[K_END]) * len;
	if (to < from + 64.0) {
		from = 0.0;
		to = len;
	}
	const int cut = s.step(K_CUT);
	if (cut == CUT_BEAT && b.bpm > 0.f) {
		double six = 60.0 / b.bpm / 4.0 * b.rate;
		int per = static_cast<int>(std::floor((to - from) / six / n));
		if (per < 1) {
			per = 1;
			n = static_cast<int>(std::max(1.0, std::floor((to - from) / six)));
			n = n > kSlicesMax ? kSlicesMax : n;
		}
		for (int k = 0; k < n; k++)
			at[k] = from + k * per * six;
		at[n] = std::min(to, from + n * per * six);
		return n;
	}
	if (cut == CUT_HAND && !(n > kCues && !s.handMoved())) {
		for (int k = 0; k < n; k++)
			at[k] = from + (k == 0 ? 0.0 : s.hand[k] / 65535.0) * (to - from);
		at[n] = to;
		for (int k = 1; k < n; k++)  // in order, a frame apart at least
			if (at[k] <= at[k - 1])
				at[k] = at[k - 1] + 1.0;
		return n;
	}
	if (cut == CUT_HITS && b.hits.size() > 1) {
		// (graine3) THRESH: the attacks kept (all at 0, as before).
		const bool all = s.k[K_THRESH] <= 0.001f;
		const float minDb = threshDb(s.k[K_THRESH]);
		int kept[kMaxHits];
		int nk = 0;
		for (size_t i = 0; i < b.hits.size() && nk < kMaxHits; i++)
			if (all || i >= b.hitDb.size() || b.hitDb[i] >= minDb)
				kept[nk++] = b.hits[i];
		int count = 0, first = -1;
		for (int i = 0; i < nk; i++)
			if (kept[i] >= from && kept[i] < to - 32.0) {
				if (first < 0)
					first = i;
				count++;
			}
		if (count >= 2) {
			if (count <= n) {
				n = count;
				for (int k = 0; k < n; k++)
					at[k] = kept[first + k];
				at[0] = from;
				at[n] = to;
				return n;
			}
			// More hits than slices: the hit nearest each of n equal places.
			int last = first - 1;
			for (int k = 0; k < n; k++) {
				double want = from + k * (to - from) / n;
				int best = last + 1;
				double bd = 1e300;
				for (int i = last + 1; i <= first + count - (n - k); i++) {
					double d = std::fabs(kept[i] - want);
					if (d < bd) {
						bd = d;
						best = i;
					}
					else if (kept[i] > want)
						break;
				}
				at[k] = kept[best];
				last = best;
			}
			at[0] = from;
			at[n] = to;
			return n;
		}
	}
	for (int k = 0; k < n; k++)
		at[k] = from + k * (to - from) / n;
	at[n] = to;
	return n;
}

/// What a hit asks: which slot, which cue (-1 = the slot's own region), the
/// note (NOTES: semitones from the slot's root), how hard, its locks, and a
/// gate in samples (-1 = the slot's pad mode decides: held, the whole sound).
struct Hit {
	int slot = 0;
	int cue = -1;
	float semis = 0.f;
	float vel = 1.f;
	int track = -1;            // the track that plays it (-1 = a pad)
	int key = -1;              // the pad or note that holds it (gate release)
	int64_t gateSamples = -1;  // -1: the pad mode's
	uint8_t lockK[kStepLocks] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
	uint8_t lockV[kStepLocks] = {};
	int64_t launchTick = -1;   // BOUCLE on the tempo: the tick it was launched on (-1 = free)
	double startFrac = 0.0;    // BOUCLE: where in the loop it starts (0..1)
	float xsemis = 0.f;        // (graine3) semitones in any mode (16 LEVELS of pitch)
	bool hand = false;         // (hiphop) DISC: the hand's own hit (the strip, D.HAND turned)
	bool slide = false;        // (lot2012 graine3) a step's SLIDE: the pitch glides from the slot's note before
	float shift = 0.f;         // a step's: its slot's KEY as it was then, set when it is struck (it may wait: MICRO, a roll)
	bool shifted = false;
};
/// (lot2012 graine3) SLIDE's glide at least (the 303's is about 60 ms).
constexpr float kSlideSeconds = 0.06f;

/// (corrmod) What MOD adds to the knobs of the slots now (PushGraine writes it). A step's
/// lock is that step's setting, MOD adds to it: the rule of the other machines.
struct KnobMoves {
	struct Move {
		int16_t slot = -1, k = 0;
		float add = 0.f;
	};
	static constexpr int kMoves = 40;
	Move m[kMoves];
	int count = 0;
	float locked(int slot, int k, uint8_t q) const {
		float v = lockValue(k, q);
		k = lockKnob(k);
		for (int i = 0; i < count; i++)
			if (m[i].slot == slot && m[i].k == k)
				v = movedKnob(k, v, m[i].add);
		return v;
	}
};
/// (corrmod) The kit as MOD moves it: the slots moved copied, the others read where they are.
struct KitMoved {
	const Kit* base = nullptr;
	uint32_t mask = 0;
	Sound own[kSlots];
};
inline const Sound& soundAt(const Kit& k, int s) { return k.slot[s]; }
inline const Sound& soundAt(const KitMoved& k, int s) { return (k.mask >> s) & 1u ? k.own[s] : k.base->slot[s]; }

/// A hit's locks, read before a voice is taken.
struct LockView {
	const KnobMoves* moves = nullptr;
	int slot = 0;
	uint8_t lockK[kStepLocks] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
	uint8_t lockV[kStepLocks] = {};
	float knobOf(const Sound& s, int k) const {
		for (int i = 0; i < kStepLocks; i++)
			if (lockKnob(lockK[i]) == k)
				return moves ? moves->locked(slot, lockK[i], lockV[i]) : lockValue(lockK[i], lockV[i]);
		return s.k[k];
	}
	/// (lot2012 graine3) The step's pitch lock (kLockSemi), semitones.
	float semiLock() const {
		for (int i = 0; i < kStepLocks; i++)
			if (lockK[i] == kLockSemi)
				return lockValue(kLockSemi, lockV[i]);
		return 0.f;
	}
};
/// computeCues() as a hit plays them: START, END, CUT, THRESH as its step locks them.
inline int hitCues(const SlotBuf& b, const Sound& s, const LockView& lv, int n, double* at, bool onTempo) {
	for (int i = 0; i < kStepLocks; i++) {
		const int k = lv.lockK[i];
		if (k != K_START && k != K_END && k != K_CUT && k != K_THRESH)
			continue;
		Sound own = s;
		own.k[K_START] = lv.knobOf(s, K_START);
		own.k[K_END] = lv.knobOf(s, K_END);
		own.k[K_CUT] = lv.knobOf(s, K_CUT);
		own.k[K_THRESH] = lv.knobOf(s, K_THRESH);
		return computeCues(b, own, n, at, onTempo);
	}
	return computeCues(b, s, n, at, onTempo);
}

struct Voice {
	bool on = false;
	int slot = -1, track = -1, key = -1, cue = -1;
	const SlotBuf* buf = nullptr;
	int mode = M_ONE;
	bool loop = false, gate = false, reverse = false;
	double pos = 0.0, from = 0.0, to = 0.0;
	double rate = 1.0, rateTarget = 1.0;
	float glideCoef = 1.f;
	float semis = 0.f;
	float xsemis = 0.f;  // (graine3) Hit::xsemis
	float sendA = 0.f, sendB = 0.f;  // its sends (a step's lock: one hit thrown in the echo)
	bool still = false;  // a loop muted: its place goes on, nothing is read
	Seam seam;  // (lot 20)
	// (lot 20) A file (or a slice) that starts away from zero: its first value taken off and let go
	// in the time its wave takes to come back, instead of 1 ms of attack that ate the transients.
	bool front = false;
	float frontL = 0.f, frontR = 0.f, frontAt = 1.f, frontStep = 1.f;
	// (lot 20) VARY: what this hit has of its own.
	float varSemi = 0.f, varGain = 1.f, varCut = 0.f;
	float sustain = 1.f;               // what a held note falls to
	float nowL = 0.f, nowR = 0.f;      // the gains, smoothed (a LEVEL turned or modulated went by steps)
	bool gainFresh = true;
	float lastL = 0.f, lastR = 0.f;    // what it gave last (volts), for the voice that takes its place
	// BOUCLE on the tempo
	bool synced = false, stretch = false;
	double head = 0.0, headStep = 0.0, len = 0.0;
	int64_t launchTick = -1;
	double framesPerTick = 0.0;
	double startHead = 0.0;
	bool flip = false;   // REVERSE turned while it plays: 2 ms down, the loop the other way, 2 ms up
	float turn = 1.f;
	double launchLate = 0.0;  // Engine::tickLate at the launch
	int rel[kMaxHits] = {};
	int nrel = 0;
	bool frontAt0 = false;
	breakcut::Stretch st;
	// (graine3) TONES / TEXTURE: the pitch kept (`rate` = the pitch, `timeRate`
	// = how fast the time goes in the free modes; on the tempo, headStep).
	bool keep = false;
	double timeRate = 1.0;
	tones::Shifter ts;
	// (moteurs) CYCLIC (Cyclic.hpp) in the place of `ts`: its cycle (samples), its seam.
	bool cyc = false;
	double cycLen = 1024.0, cycPer = 0.0;
	float cycXf = 0.2f;
	cyclic::Shifter cs;
	template <class S>
	void keepSample(const S& src, double at, double pitch, float& l, float& r) {
		if (cyc)
			cs.sample(src, at, pitch, cycLen, cycXf, l, r, cycPer);
		else {
			// (lot 20) TONES holds the fronts in time (backwards there is none: a sound rises to its hit)
			if (reverse || ts.kind != tones::TONES)
				ts.fronts(nullptr, 0);
			else if (synced)
				ts.fronts(rel + (frontAt0 ? 0 : 1), nrel - (frontAt0 ? 0 : 1));
			else
				ts.fronts(buf->fronts.data(), static_cast<int>(buf->fronts.size()));
			ts.sample(src, at, pitch, static_cast<int>(0.012 * buf->rate), l, r);
		}
	}
	// (moteurs) VOICE (Params.hpp), read when the hit starts; 0 = what follows is not used.
	int kind = VK_OFF;
	transwave::Reader tw;
	double twAt = 0.0, twStep = 0.0;  // how far the place has moved, frames of the file
	double twLeft = 0.0;              // samples left, one-shot (< 0: as long as it is held)
	float twPos = 0.f, twSmooth = 1.f, twEven = 0.f;
	tape::Voice tp;
	int tapeId = 0;
	clocked::Voice cl;
	disc::Voice dv;  // (hiphop) DISC
	float discTime = 2.f;
	elastic::Reader el;  // (puces) ELASTIC
	double elAt = 0.0, elStep = 1.0, elForm = 1.0, elPer = 2.0;  // how far the time has gone (frames), its speed, the formants, the grain
	float elTrack = 0.f, elFlat = 0.f;
	bool elBack = false;
	bool clocks() const { return kind == VK_CMI || kind == VK_LM1 || kind == VK_SP; }
	/// The tape's speed over the voice's rate, for one sample.
	struct RateHold {
		Voice& v;
		double was;
		explicit RateHold(Voice& x) : v(x), was(x.rate) {
			if (x.kind == VK_TAPE)
				x.rate *= x.tp.speed;
		}
		~RateHold() { v.rate = was; }
	};
	/// The head's read: the file, or through the converter's clock (`head` 1 = a loop's seam).
	void headSample(double at, double step, int head, float& l, float& r);
	/// The attacks of a loop on the tempo read from its end (0 stays the first).
	void mirrorHits() {
		const int n = static_cast<int>(len);
		for (int a = 1, b = nrel - 1; a <= b; a++, b--) {
			const int x = n - rel[a], y = n - rel[b];
			rel[a] = y;
			rel[b] = x;
		}
	}
	// (graine3) The loop inside the region (L.DIR, L.START, L.XFADE): after the
	// first pass it goes round [loopA, loopB), forward or back and forth, its
	// seam crossfaded (equal power) over `xf` frames. Off (`fancy` false) at the
	// defaults: the loop of before, to the bit.
	bool fancy = false, ping = false;
	bool wrapped = false;  // it went past its loop's end once
	int dir = 1;
	double loopA = 0.0, loopB = 0.0, xf = 0.0;
	float loopMod = 0.f;  // (graine3, MOD) START modulated: the loop's start moves (fraction of the region)
	// (graine3) The modulations of the slot (FORET's way, by voice): two LFO
	// (synced or free, reset at the hit), an AD envelope, the pitch envelope;
	// what they give at the control rate, by destination.
	bool modOn = false, modFresh = true;
	double lfoPh[2] = {};
	float lfoHeld[2] = {};
	float menv = 0.f, penv = 1.f;
	int menvStage = 0;
	float mPitch = 0.f, mStart = 0.f, mCut = 0.f, mGrain = 0.f, mPan = 0.f, mIns = 0.f, mLevel = 0.f;
	// the envelope: 0 attack, 1 hold, 2 decay, 3 release
	int stage = 0;
	float env = 0.f, attackInc = 1.f, decayCoef = 0.999f, releaseCoef = 0.99f;
	int64_t holdLeft = -1;   // samples, -1 = endless (FREE)
	int64_t gateLeft = -1;   // a step's LEN: the gate releases after it
	float fenv = 1.f, fenvCoef = 0.999f;
	float fenvUp = 0.f, fenvSus = 0.f, fenvRel = 0.999f;  // (29/12) its attack (a sample; 0 = none or done), what it falls to, its release
	// (29/12) What is before the filter (DrvPos PRE, FoldPos PRE), and the drive just after GRAINE's own (POST). `ownDrive`: the share of the drive where it
	// always was (in 12 ms from a place to another); `late`: what the slot's chain has after its MODEL.
	core::shape::Dirt pre;
	core::shape::Set preSet, lateSet;
	float ownDrive = -1.f, ownDriveTo = 1.f;
	float vel = 1.f;
	uint32_t age = 0;
	float fade = 1.f, fadeStep = 0.f;  // a quick fade out (choke, a new hit, stop)
	// the filter
	float ic1[2] = {}, ic2[2] = {}, hp[2] = {};
	float a1 = 1.f, a2 = 0.f, a3 = 0.f;
	bool filterOn = false;
	float hpCoef = 0.f;
	float drive = 0.f, driveNorm = 1.f, crushStep = 0.f;
	float gainL = 1.f, gainR = 1.f;
	uint8_t lockK[kStepLocks] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
	uint8_t lockV[kStepLocks] = {};
	float level = 0.f;  // the envelope heard (the pads' light)
	// (graine2) DRIVE TYPE (core/Drive.hpp): SOFT = the tanh below; else a Stage a side.
	int dtype = core::drive::DT_SOFT;
	core::drive::Set dset;
	core::drive::Stage dst[2];
	// (graine2) What the slot's chain reads from its youngest voice (control rate):
	// the filter TYPE (0 = GRAINE's own, on the voice), its cutoff 0..1 with the
	// envelope in, its RESO, DOWNSMP and the EQ (with this voice's locks).
	int ftype = 0;
	float slotCut = 1.f, slotReso = 0.f, slotDown = 0.f, slotLow = 0.f, slotHigh = 0.f;
	// (graine3) GRAIN, the Arbhar of BRUME on the slot's file: a cloud around the
	// head (the head moves at G.SPEED: 0 = frozen; START turned = the head
	// scans), grains clocked every length / N (N overlap, two at least: no
	// hole), each taking its place (sprayed behind the head), length, pitch and
	// deviation (Arbhar's laws), window (Arbhar's table) and direction when it
	// starts and keeping them; levelled by 1 / sqrt(N x mean(w^2)) as Arbhar's.
	struct Grain {
		double pos = 0.0, rate = 1.0;
		float age = 0.f, len = 0.f;  // len 0 = free
		float gain = 1.f, gl = 1.f, gr = 1.f;
		int row = 32;
	};
	static constexpr int kGrains = 32;
	Grain grain[kGrains];
	bool grainOn = false;
	float gMix = 1.f, gSpread = 0.5f, gNorm = 1.f, gWin = 0.5f, gDev = 0.5f, gRev = 0.f, gSprayKnob = 0.1f;
	double gSpeed = 0.25, gSize = 4800.0, gInterval = 2400.0, gSpray = 0.0, gRate = 1.0;
	double gClock = 0.0;
	float gStartAt = -1.f;  // START as the head last took it (the scan)
	uint32_t rng = 0x2545F491u;
	float unit() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) / 16777216.f;
	}

	/// The value of knob `k` for this voice: the slot's, or the lock of its step.
	float knobOf(const Sound& s, int k) const {
		for (int i = 0; i < kStepLocks; i++)
			if (lockKnob(lockK[i]) == k)
				return moves ? moves->locked(slot, lockK[i], lockV[i]) : lockValue(lockK[i], lockV[i]);
		return s.k[k];
	}
	const KnobMoves* moves = nullptr;  // (corrmod)
};

/// (graine2) A slot's chain after its voices (one TrackChain a side) and
/// whether its voices go through it.
inline void Voice::headSample(double at, double step, int head, float& l, float& r) {
	if (!clocks()) {
		headRead(*buf, at, step, l, r);
		return;
	}
	const SlotBuf& b = *buf;
	if (kind == VK_SP) {  // (hiphop)
		l = r = cl.dropSample([&b](double p, double grid) { return gridRead(b, p, grid); }, at, head);
		return;
	}
	l = r = cl.sample([&b](double p, double grid) { return gridRead(b, p, grid); }, at, step, head);
}
struct SlotFx {
	foret::TrackChain ch[2];
	bool on = false;     // control rate: something of the chain or the insert is on
	bool awake = false;  // it runs: voices, or a tail not yet silent
	int quiet = 0;       // samples of silence with no voice
	float l = 0.f, r = 0.f;  // this sample's voices (volts)
	float sendA = 0.f, sendB = 0.f;  // the sends of its youngest voice, kept for the tail
	// (graine3, point 12) While what comes in is the same left and right (a mono
	// file, PAN in the middle), the right chain is the left one's twin: it is not
	// run, its output is the left's (the same sum, the same state: the sound to the
	// bit). The first sample that differs, the twin is copied over and both run.
	bool mono = true;
	float cutAt = -1.f, resoAt = -1.f, downAt = -1.f, lowAt = -99.f, highAt = -99.f;
	int kindAt = -1;
	// (lot2012 graine2) The kinds past VOWEL (RACINE's bodies) run mono: one cell on
	// the middle, given back to each side at that side's level (a panned voice
	// stays where it is; a wide file narrows). Their levels, followed over ~10 ms.
	float envL = 0.f, envR = 0.f;
	// (29/12) The drive after a MODEL (DrvPos POST), the fold after the filter (FoldPos POST).
	core::shape::Dirt late;
	core::shape::Set lateSet;
};
/// (graine2) Seconds of silence after which a slot's chain sleeps.
constexpr float kSlotRest = 3.f;

struct Engine {
	double penvMul = 1.0;  // (lot1512 sounddesign) MOD:PITCH as a rate (PushGraine sets it; 1 = as before)
	const SlotBuf* buf[kSlots] = {};
	// (graine3) LAYERS (Tonverk): more files in a slot, one taken at each hit
	// (by the velocity, in turn, at random: K_LAYER).
	const SlotBuf* lay[kSlots][kLayers - 1] = {};
	uint8_t robin[kSlots] = {};
	tape::Rack tapes;   // (moteurs) VOICE TAPE: where each key's tape is
	int64_t clock = 0;  // samples since the start
	double tickPos = 0.0;  // (hiphop) Core's clock, the fraction of a tick in (DISC's fader); free when it is stopped
	double tickless = 1e9;  // (lot 20) ticks gone by since Core's last one: stopped, the fader opens on the hit (it fell on a shut one)
	double cueAt[kSlots] = {-1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0};  // (graine3) CUE: where each slot was
	uint32_t layRng = 0x7F4A7C15u;
	/// The buffer a hit of slot `s` at velocity `vel` plays.
	const SlotBuf* pickLayer(int s, float vel, int how) {
		const SlotBuf* all[kLayers] = {buf[s]};
		int n = 1;
		for (int j = 0; j < kLayers - 1; j++)
			if (lay[s][j] && lay[s][j]->ok())
				all[n++] = lay[s][j];
		if (n == 1)
			return buf[s];
		int i = 0;
		if (how == LY_VEL)
			i = static_cast<int>(clamp01(vel) * n * 0.9999f);
		else if (how == LY_RANDOM) {
			layRng ^= layRng << 13;
			layRng ^= layRng >> 17;
			layRng ^= layRng << 5;
			i = static_cast<int>(layRng % static_cast<uint32_t>(n));
		}
		else
			i = robin[s]++ % n;
		return all[i < 0 ? 0 : (i >= n ? n - 1 : i)];
	}
	Voice voice[kVoices];
	float sr = 48000.f;
	float bpm = 120.f;
	float energyFlt = 0.f;   // ENERGY over the filters: -1..1 (0 = none)
	float duckDepth = 0.f, duckEnv = 0.f, duckRelCoef = 0.999f;
	core::DuckGain duckLaw;  // (lot22)
	float sc = 0.f;          // the kick of the side-chain bus, this sample
	float sendAL = 0.f, sendAR = 0.f, sendBL = 0.f, sendBR = 0.f;  // this sample's sends (the slots' own amounts in)
	float slotLevel[kSlots] = {};    // the light of each slot (0..1, the loudest voice)
	uint32_t ageNow = 0;
	int control = 0;         // the control rate: every 16 samples
	int playingVoices = 0;
	uint32_t strikes = 0;    // tests
	uint32_t late = 0;       // the steps struck late since the surface looked, the last one's velocity and pitch, their slots
	float lateVel = 0.f, lateSemis = 0.f;
	uint8_t lateSlots = 0;
	// Rolls: hits waiting their sample.
	struct Pending {
		int64_t left = -1;
		Hit hit;
	};
	Pending pending[32];  // (lot2012 graine3) 16 -> 32: the MICRO of eight tracks and their rolls
	// The transposition each slot gets from KEY (semitones, the surface sets it).
	float keyShift[kSlots] = {};
	// (graine2) Each slot's chain and insert (the insert's state is the surface's sound).
	SlotFx sfx[kSlots];
	core::Insert ins[kSlots];
	// (graine3) Track: the mutes and solos of the slots (the surface sets
	// `audible`, a bit a slot); each slot's gain glides there in 5 ms.
	uint8_t audible = 0xFF;
	// (corr rythme, C14, A1 of the console lot) The musical mute: `tails` on, a
	// slot not heard takes no new hit and the sound already playing finishes
	// (its gain stays; a loop closes, it would not finish); a slot of `dry`
	// (Mute held + the button twice) closes in 5 ms as before. `tails` off (an engine of before): every mute is dry.
	bool tails = false;
	uint8_t dry = 0;
	// (corr2 rythme, R1) Core's musical mute of the machine (Instrument::notesOff):
	// no new hit of the sequencer (its rolls neither), what plays rings on, a loop
	// fades in 1 s (it would never end); the slots as if muted with `tails`, an
	// engine of before too (the musical mute everywhere: U5).
	bool notesOff = false;
	float mixGain[kSlots] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	float gainCoef = 0.0104f;  // (lot 20) a voice's gain: 2 ms
	bool mixMoving = false;

	/// Not on the audio thread when the rate changes (the inserts may allocate).
	void setSampleRate(float r) {
		sr = r > 1000.f ? r : 48000.f;
		gainCoef = 1.f - std::exp(-1.f / (0.002f * sr));  // (lot 20)
		cutCoef = std::exp(-1.f / (0.001f * sr));
		for (SlotFx& f : sfx)
			for (foret::TrackChain& c : f.ch)
				c.setSampleRate(sr);
		for (core::Insert& i : ins)
			i.setSampleRate(sr);
	}
	/// UI thread, at each frame: the inserts' big engines made when chosen.
	void serviceInserts() {
		for (core::Insert& i : ins)
			i.serviceUi();
	}
	bool busy() const {
		for (const Voice& v : voice)
			if (v.on)
				return true;
		for (const SlotFx& f : sfx)
			if (f.awake)
				return true;
		for (const Pending& p : pending)
			if (p.left >= 0)
				return true;
		return false;
	}
	void reset() {
		for (Voice& v : voice)
			v.on = false;
		for (Pending& p : pending)
			p.left = -1;
		playingVoices = 0;
		duckEnv = 0.f;
		for (SlotFx& f : sfx) {
			f.awake = false;
			f.quiet = 0;
		}
	}

	// --- the hits ------------------------------------------------------------------------
	/// Slot `s`'s voices fade out over `ms` (a new hit, a choke, a stop).
	void fadeSlot(int s, float ms = 3.f, int exceptKey = -999) {
		for (Voice& v : voice)
			if (v.on && v.slot == s && v.key != exceptKey && v.fadeStep == 0.f)
				v.fadeStep = 1.f / std::max(1.f, ms * 0.001f * sr);
	}
	void fadeAll(float ms = 10.f) {
		for (Voice& v : voice)
			if (v.on && v.fadeStep == 0.f)
				v.fadeStep = 1.f / std::max(1.f, ms * 0.001f * sr);
	}
	/// The voices of slot `s` whose key is `key` release (a pad let go: GATE).
	void release(int s, int key) {
		for (Voice& v : voice)
			if (v.on && v.slot == s && v.key == key && v.gate && v.stage < 3)
				v.stage = 3;
	}
	bool slotPlays(int s) const {
		for (const Voice& v : voice)
			if (v.on && v.slot == s && v.fadeStep == 0.f && v.stage < 3)
				return true;
		return false;
	}
	/// Slot `s` loops now (a scene keeps it as playing).
	bool slotLoops(int s) const {
		for (const Voice& v : voice)
			if (v.on && v.slot == s && v.fadeStep == 0.f && v.stage < 3 && (v.loop || v.synced))
				return true;
		return false;
	}
	/// Some voice reads buffer `b` (a buffer replaced is freed once none does).
	bool reads(const SlotBuf* b) const {
		for (const Voice& v : voice)
			if (v.on && v.buf == b)
				return true;
		return false;
	}
	/// Where slot `s`'s youngest voice is in its file (0..1), -1 = silent.
	float playhead(int s) const {
		const Voice* y = nullptr;
		for (const Voice& v : voice)
			if (v.on && v.slot == s && (!y || v.age > y->age))
				y = &v;
		if (!y || !y->buf || y->buf->frames <= 0)
			return -1.f;
		double p = y->synced ? y->from + (y->reverse ? mirror(y->head, y->len) : y->head) : y->pos;
		return static_cast<float>(p / y->buf->frames);
	}
	/// A hit `delay` samples from now (a roll).
	void later(const Hit& h, int64_t delay) {
		for (Pending& p : pending)
			if (p.left < 0) {
				p.left = delay;
				p.hit = h;
				return;
			}
	}
	float cutL = 0.f, cutR = 0.f, cutToL = 0.f, cutToR = 0.f, cutCoef = 0.99f;  // (lot 20) what was cut dead, let go in 5 ms
	Voice* freeVoice() {
		Voice* best = nullptr;
		{  // (lot 20) sixteen heard: the oldest fades while the new one has a place of its own (it was cut dead: a click)
			int n = 0;
			Voice* old = nullptr;
			for (Voice& v : voice)
				if (v.on && v.fadeStep == 0.f) {
					n++;
					if (!old || v.age < old->age)
						old = &v;
				}
			if (n >= kPolyphony && old)
				old->fadeStep = 1.f / std::max(1.f, 0.005f * sr);
		}
		for (Voice& v : voice)
			if (!v.on)
				return &v;
		// The oldest of those fading, else the oldest.
		for (Voice& v : voice)
			if (v.fadeStep > 0.f && (!best || v.age < best->age))
				best = &v;
		if (best)
			return best;
		for (Voice& v : voice)
			if (!best || v.age < best->age)
				best = &v;
		return best;
	}
	/// Plays hit `h` with the slots' settings `kit` now. False: nothing to play.
	KnobMoves moves;  // (corrmod)
	template <class K>
	bool strike(const Hit& h, const K& kit) {
		if (h.slot < 0 || h.slot >= kSlots)
			return false;
		if (tails && !((audible >> h.slot) & 1u))
			return false;  // (corr rythme, C14) muted: no new hit, what plays rings on
		if (!buf[h.slot] || !buf[h.slot]->ok())
			return false;
		const Sound& s = soundAt(kit, h.slot);
		if (h.shifted)
			keyShift[h.slot] = h.shift;
		LockView tmp;
		tmp.moves = moves.count ? &moves : nullptr;
		tmp.slot = h.slot;
		for (int i = 0; i < kStepLocks; i++) {
			tmp.lockK[i] = lockKnown(h.lockK[i]) ? h.lockK[i] : 0xFF;
			tmp.lockV[i] = h.lockV[i];
		}
		const SlotBuf* b = pickLayer(h.slot, h.vel, static_cast<int>(std::lround(tmp.knobOf(s, K_LAYER))));  // (graine3) the layer of this hit
		const int mode = static_cast<int>(std::lround(tmp.knobOf(s, K_MODE)));
		const int padMode = static_cast<int>(std::lround(tmp.knobOf(s, K_PADMODE)));
		const int sync = static_cast<int>(std::lround(tmp.knobOf(s, K_SYNC)));
		const int choke = static_cast<int>(std::lround(tmp.knobOf(s, K_CHOKE)));
		if (mode != M_NOTES)
			fadeSlot(h.slot);
		if (choke > 0)
			for (int o = 0; o < kSlots; o++)
				if (o != h.slot && soundAt(kit, o).step(K_CHOKE) == choke)
					fadeSlot(o);
		if (mode == M_NOTES) {  // eight at most: the oldest note of the slot fades
			int n = 0;
			Voice* oldest = nullptr;
			for (Voice& v : voice)
				if (v.on && v.slot == h.slot && v.fadeStep == 0.f) {
					n++;
					if (!oldest || v.age < oldest->age)
						oldest = &v;
				}
			if (n >= kNoteVoices && oldest)
				oldest->fadeStep = 1.f / std::max(1.f, 0.004f * sr);
		}
		Voice* vp = freeVoice();
		if (!vp)
			return false;
		Voice& v = *vp;
		const bool wasOn = v.on;
		uint8_t lk[kStepLocks], lv[kStepLocks];
		for (int i = 0; i < kStepLocks; i++) {
			lk[i] = tmp.lockK[i];
			lv[i] = tmp.lockV[i];
		}
		// A voice taken while it played: a fresh one (its Stretch reset too).
		if (wasOn) {  // (lot 20)
			cutL += v.lastL;
			cutR += v.lastR;
			cutToL += v.lastL;
			cutToR += v.lastR;
		}
		v.on = false;
		v.lastL = v.lastR = 0.f;
		v.gainFresh = true;
		v.seam = Seam();
		v.slot = h.slot;
		v.track = h.track;
		v.key = h.key;
		v.cue = h.cue;
		v.buf = b;
		v.mode = mode;
		v.age = ++ageNow;
		v.vel = h.vel < 0.f ? 0.f : (h.vel > 1.f ? 1.f : h.vel);
		v.semis = h.semis;
		v.xsemis = h.xsemis + tmp.semiLock();  // (lot2012 graine3) + a step's pitch lock
		v.modFresh = true;  // (graine3) the modulations start again
		v.lfoPh[0] = v.lfoPh[1] = 0.0;
		v.menv = 0.f;
		v.menvStage = 0;
		v.penv = 1.f;
		v.mPitch = v.mStart = v.mCut = v.mGrain = v.mPan = v.mIns = v.mLevel = v.loopMod = 0.f;
		for (int i = 0; i < kStepLocks; i++) {
			v.lockK[i] = lk[i];
			v.lockV[i] = lv[i];
		}
		v.fade = 1.f;
		v.fadeStep = 0.f;
		v.ic1[0] = v.ic1[1] = v.ic2[0] = v.ic2[1] = v.hp[0] = v.hp[1] = 0.f;
		v.dtype = core::drive::DT_SOFT;  // (graine2) a fresh drive
		v.dst[0].reset();
		v.dst[1].reset();
		v.pre.strike();  // (29/12)
		v.pre.vel = v.vel;
		v.ownDrive = -1.f;
		v.reverse = v.knobOf(s, K_REVERSE) > 0.5f;
		// GATE and BOUCLE (pad mode) stop when the pad is let go; BOUCLE and
		// BASCULE loop the region; the BOUCLE mode always loops.
		v.gate = padMode == PM_GATE || padMode == PM_LOOP || h.gateSamples >= 0 || mode == M_NOTES;
		v.loop = padMode == PM_LOOP || padMode == PM_TOGGLE || mode == M_LOOP;
		v.gateLeft = h.gateSamples;
		v.synced = false;
		v.still = false;
		v.stretch = false;
		v.st.reset();
		// (moteurs) VOICE: a transwave and a tape are never put on the tempo.
		v.kind = std::max(0, std::min(static_cast<int>(VK_COUNT) - 1, static_cast<int>(std::lround(tmp.knobOf(s, K_VKIND)))));
		if (v.kind == VK_TRANS && !b->waves.ok())
			v.kind = VK_OFF;
		const bool ownTime = v.kind == VK_TRANS || v.kind == VK_TAPE || v.kind == VK_DISC || v.kind == VK_ELAST;
		v.keep = syncKeepsPitch(sync) && !ownTime;  // (graine3)
		v.ts.reset();
		if (v.keep)
			v.ts.setup(sync == SY_TEXTURE ? tones::TEXTURE : tones::TONES, sr);
		v.cyc = sync == SY_CYCLIC;  // (moteurs)
		v.cs.reset();
		for (Voice::Grain& gg : v.grain)
			gg.len = 0.f;
		v.gClock = 0.0;
		v.gStartAt = -1.f;
		v.rng = 0x9E3779B9u ^ (ageNow * 0x85EBCA6Bu) ^ static_cast<uint32_t>(h.slot * 7919);
		v.varSemi = v.varCut = 0.f;
		v.varGain = 1.f;
		const float vary = clamp01(v.knobOf(s, K_VARY));
		if (vary > 0.001f) {  // (lot 20) as a hand: a little higher or lower, a weaker hit darker too
			const uint32_t keep = v.rng;
			v.unit();
			v.varSemi = vary * 0.6f * (v.unit() + v.unit() - 1.f);
			const float weak = v.unit() * vary;
			v.varGain = std::pow(10.f, -0.3f * weak);
			v.varCut = -0.12f * weak * (0.5f + v.unit());
			v.rng = keep;
		}
		(void) wasOn;
		const double fileRate = b->rate / static_cast<double>(sr);
		const float tune = v.knobOf(s, K_TUNE) + v.knobOf(s, K_FINE) + keyShift[h.slot] + v.xsemis;
		const bool onTempo = (mode == M_LOOP || mode == M_SLICE) && sync != SY_FREE && b->bpm > 0.f && b->loopFrames > 0.0 && !ownTime;
		const double tempo = b->bpm > 0.f ? static_cast<double>(bpm) / b->bpm : 1.0;
		// The region.
		if (mode == M_LOOP && onTempo) {
			// On the tempo: START / END on the sixteenths of the loop's bars.
			const int n16 = std::max(1, b->loopTicks() / 6);
			int a = static_cast<int>(std::lround(clamp01(v.knobOf(s, K_START)) * n16));
			int e = static_cast<int>(std::lround(clamp01(v.knobOf(s, K_END)) * n16));
			if (e <= a) {
				a = 0;
				e = n16;
			}
			const double six = b->loopFrames / n16;
			v.from = a * six;
			v.to = e * six;
			v.len = v.to - v.from;
			v.synced = true;
			v.stretch = sync == SY_STRETCH;
			v.headStep = tempo * fileRate;
			v.framesPerTick = b->loopFrames / static_cast<double>(b->loopTicks());
			v.launchTick = h.launchTick;
			v.launchLate = h.launchTick >= 0 ? tickLate : 0.0;
			double start = h.startFrac > 0.0 ? std::floor(clamp01(static_cast<float>(h.startFrac)) * (e - a)) * six : 0.0;
			if (h.cue >= 0) {  // a cue pad: from that cue of the loop
				double at[kSlicesMax + 1];
				int n = hitCues(*b, s, tmp, cueCount(s), at, true);
				if (h.cue < n)
					start = std::max(0.0, std::floor((at[h.cue] - v.from) / six + 0.5) * six);
			}
			if (v.reverse && start > 0.0)
				start = v.len - start;  // backwards from there
			v.startHead = start;
			v.head = start;
			v.pos = v.from + v.head;
			v.rate = v.stretch || v.keep ? fileRate * std::pow(2.0, tune / 12.0) : v.headStep;
			v.nrel = 0;
			for (int hh : b->fronts)  // (lot 20) the real ones
				if (hh >= v.from && hh < v.to && v.nrel < kMaxHits)
					v.rel[v.nrel++] = static_cast<int>(hh - v.from);
			v.frontAt0 = v.nrel > 0 && v.rel[0] == 0;  // (lot 20) the loop starts on one
			if (v.nrel == 0 || v.rel[0] != 0) {
				// frame 0 first
				int n = v.nrel < kMaxHits ? v.nrel : kMaxHits - 1;
				for (int i = n; i > 0; i--)
					v.rel[i] = v.rel[i - 1];
				v.rel[0] = 0;
				v.nrel = n + 1;
			}
			v.flip = false;
			v.turn = 1.f;
			if (v.reverse)
				v.mirrorHits();
		}
		else {
			double at[kSlicesMax + 1];
			if (mode == M_SLICE || (mode != M_NOTES && h.cue >= 0)) {
				int want = mode == M_SLICE ? static_cast<int>(std::lround(v.knobOf(s, K_SLICES))) : cueCount(s);
				int n = hitCues(*b, s, tmp, want, at, false);
				int c = h.cue < 0 ? 0 : (h.cue >= n ? n - 1 : h.cue);
				v.from = at[c];
				v.to = mode == M_SLICE ? at[c + 1] : at[n];
			}
			else {
				double len = static_cast<double>(b->frames);
				v.from = clamp01(v.knobOf(s, K_START)) * len;
				v.to = clamp01(v.knobOf(s, K_END)) * len;
				if (v.to < v.from + 64.0) {
					v.from = 0.0;
					v.to = len;
				}
			}
			double r = fileRate * std::pow(2.0, (tune + (mode == M_NOTES ? h.semis : 0.f)) / 12.0);
			if (mode == M_SLICE && onTempo && sync == SY_VARI)
				r *= tempo;
			v.rateTarget = r;
			v.timeRate = fileRate * (mode == M_SLICE && onTempo ? tempo : 1.0 / cyclic::stretchTimes(v.knobOf(s, K_STRETCH)));  // (graine3) TONES: the time alone; (moteurs) STRETCH
			float gl = mode == M_NOTES ? glideSeconds(v.knobOf(s, K_GLIDE)) : 0.f;
			if (h.slide)  // (lot2012 graine3) a step's SLIDE, in any mode
				gl = std::max(gl, kSlideSeconds);
			// Glide from the slot's last note (the youngest voice of the slot).
			const Voice* last = nullptr;
			if (gl > 0.0005f)
				for (const Voice& o : voice)
					if (&o != &v && o.on && o.slot == h.slot && (!last || o.age > last->age))
						last = &o;
			v.rate = last ? last->rate : r;
			v.glideCoef = gl > 0.0005f ? 1.f - std::exp(-1.f / (gl * sr / 4.f)) : 1.f;
			v.pos = v.reverse ? v.to - 1.0 : v.from;
			// (graine3) CUE: a hit of the slot's own region goes on from where it was last.
			if (h.cue < 0 && v.knobOf(s, K_CUEMODE) > 0.5f && cueAt[h.slot] > v.from && cueAt[h.slot] < v.to - 64.0)
				v.pos = cueAt[h.slot];
			v.dir = v.reverse ? -1 : 1;
			v.wrapped = false;
			loopShape(v, s);
		}
		// The envelope.
		v.stage = 0;
		v.env = 0.f;
		v.attackInc = 1.f / std::max(1.f, attackSeconds(v.knobOf(s, K_ATTACK)) * sr);
		const int hold = static_cast<int>(std::lround(v.knobOf(s, K_HOLD)));
		v.holdLeft = hold > H_FREE && hold < H_COUNT ? static_cast<int64_t>(kHoldBeats[hold] * 60.f / std::max(20.f, bpm) * sr) : -1;
		const float dk = v.knobOf(s, K_DECAY);
		// WHOLE after a HOLD: closed in 30 ms (its level never came down, HOLD did nothing).
		v.decayCoef = decayEndless(dk) ? (v.holdLeft >= 0 ? std::exp(std::log(0.001f) / (0.03f * sr)) : 1.f) : std::exp(std::log(0.001f) / (decaySeconds(dk) * sr));
		// The release (gate let go): the decay, at least 20 ms (WHOLE: 30 ms); (lot 20) or RELEASE.
		const float rk = v.knobOf(s, K_REL);
		float rel = !releaseAsDecay(rk) ? decaySeconds(rk) : (decayEndless(dk) ? 0.03f : std::max(0.02f, decaySeconds(dk)));
		v.sustain = clamp01(v.knobOf(s, K_SUST));  // (lot 20) a held note, a loop: DECAY falls to it
		if (v.sustain < 0.999f && decayEndless(dk) && v.holdLeft < 0)
			v.decayCoef = std::exp(std::log(0.001f) / (1.5f * sr));  // DECAY at WHOLE has no time of its own
		v.releaseCoef = std::exp(std::log(0.001f) / (rel * sr));
		// AD (FREE hold, a decay, one-shot): the decay right after the attack.
		v.fenv = 1.f;
		v.fenvCoef = std::exp(std::log(0.001f) / (fdecaySeconds(v.knobOf(s, K_FDECAY)) * sr));
		{  // (29/12)
			const float fa = v.knobOf(s, K_FATT), fr = v.knobOf(s, K_FREL);
			v.fenvUp = fa > 0.f ? 1.f / std::max(1.f, attackSeconds(fa) * sr) : 0.f;
			if (fa > 0.f)
				v.fenv = 0.f;
			v.fenvRel = releaseAsDecay(fr) ? v.fenvCoef : std::exp(std::log(0.001f) / (fdecaySeconds(fr) * sr));
		}
		v.on = true;
		v.level = 0.f;
		control = 0;
		if (v.kind != VK_OFF) {  // (moteurs)
			v.cl.reset();
			if (v.kind == VK_DISC && tickless > 3.0)
				tickPos = 0.0;
			if (v.kind == VK_DISC)  // (hiphop)
				v.dv.start(static_cast<int>(std::lround(v.knobOf(s, K_DMOVE))), h.hand, v.rng);
			if (v.kind == VK_ELAST) {  // (puces)
				v.el.reset(v.rng);
				v.elAt = 0.0;
				v.elBack = (v.knobOf(s, K_ETIME) < 0.f) != v.reverse;
			}
			v.tw.reset();
			v.twAt = 0.0;
			v.twLeft = v.gate || v.loop ? -1.0 : (v.to - v.from) / fileRate;
			v.tapeId = h.slot * 65536 + (static_cast<int>(std::lround(h.semis)) + 128) * 256 + (h.cue < 0 ? 255 : h.cue & 255);
			if (v.kind == VK_TAPE) {  // the tape starts where the spring has brought it back to
				// A key still down when it is struck again (a step over a step): it came up in time.
				bool down = false;
				for (const Voice& o : voice)
					down = down || (&o != &v && o.on && o.kind == VK_TAPE && o.tapeId == v.tapeId && o.stage < 3);
				const double left = down ? 0.0 : std::min(tapes.left(v.tapeId, clock, sr), 0.9 * (v.to - v.from) / b->rate);
				v.tp.start(static_cast<uint32_t>(v.tapeId), left);
				v.pos += (v.reverse ? -left : left) * b->rate;
			}
		}
		// (lot 20) ATTACK at 0: the file's own front, whole. (A TRANSWAV or an ELASTIC starts inside a
		// wave, a cloud has its windows: 1 ms, as before.)
		v.front = v.knobOf(s, K_ATTACK) <= 0.f && !(v.kind == VK_TRANS || v.kind == VK_ELAST || v.kind == VK_DISC);
		v.frontAt = 1.f;
		if (v.front) {
			v.env = 1.f;
			v.stage = 1;
		}
		updateVoice(v, s);
		// A modulation of START moves where a hit read once starts (loops, grains and the
		// readings of their own follow it as they play).
		if (v.mStart != 0.f && !v.synced && !v.loop && !v.grainOn && v.kind != VK_TRANS && v.kind != VK_ELAST && v.kind != VK_DISC)
			v.pos = std::max(v.from, std::min(v.to - 64.0, v.pos + static_cast<double>(v.mStart) * (v.to - v.from)));
		strikes++;
		return true;
	}
	/// `straight`: Core's position without the swing nor the GROOVE, in ticks (< 0: unknown).
	/// The tick comes later (or sooner) than it by tickLate: a loop follows the straight clock.
	/// Under a sample and a half, none: the whole ticks.
	double tickLate = 0.0;
	void tickAt(int64_t tick, double straight) {
		tickLate = straight >= 0.0 ? straight - static_cast<double>(tick) : 0.0;
		if (std::fabs(tickLate) < 1.5 * 0.4 * static_cast<double>(bpm) / sr)
			tickLate = 0.0;
	}
	/// BOUCLE on the tempo: at every tick of Core, each loop's head put back
	/// where the bars say (the drift of a sample, never more).
	void syncTick(int64_t tick) {
		tickPos = static_cast<double>(tick);
		tickless = 0.0;
		for (Voice& v : voice) {
			if (!v.on || !v.synced || v.launchTick < 0 || tick < v.launchTick)
				continue;
			double want = v.startHead + (static_cast<double>(tick - v.launchTick) + tickLate - v.launchLate) * v.framesPerTick;
			want = std::fmod(want, v.len);
			if (want < 0.0)
				want += v.len;
			double d = want - v.head;
			if (d > 0.5 * v.len)
				d -= v.len;
			else if (d < -0.5 * v.len)
				d += v.len;
			if (std::fabs(d) > 0.5)
				v.head = want;
		}
	}

	// --- the control rate -----------------------------------------------------------------------
	/// (graine3) The slot's modulations of voice `v`, one control period on (none at the hit).
	void modulate(Voice& v, const Sound& s) {
		auto stepOf = [&](int k) { return static_cast<int>(std::lround(v.knobOf(s, k))); };  // a step may lock them
		const int d1 = stepOf(K_L1DEST), d2 = stepOf(K_L2DEST), de = stepOf(K_MEDEST);
		const float pe = v.knobOf(s, K_PEAMT);
		v.modOn = d1 != MD_OFF || d2 != MD_OFF || de != MD_OFF || std::fabs(pe) > 1e-4f;
		if (!v.modOn) {
			v.mPitch = v.mStart = v.mCut = v.mGrain = v.mPan = v.mIns = v.mLevel = v.loopMod = 0.f;
			return;
		}
		const float dt = v.modFresh ? 0.f : 16.f / sr;
		v.modFresh = false;
		float out[MD_COUNT] = {};
		for (int i = 0; i < 2; i++) {
			const int dest = i ? d2 : d1;
			if (dest == MD_OFF)
				continue;
			const float rate = v.knobOf(s, i ? K_L2RATE : K_L1RATE);
			const bool sync = v.knobOf(s, i ? K_L2SYNC : K_L1SYNC) > 0.5f;
			const double hz = sync ? static_cast<double>(std::max(20.f, bpm)) / 60.0 / kLfoSyncBeats[lfoSyncIndex(rate)] : lfoFreeHz(rate);
			double ph = v.lfoPh[i] + hz * dt;
			const bool wrapped = ph >= 1.0 || v.lfoPh[i] == 0.0;
			ph -= std::floor(ph);
			v.lfoPh[i] = ph == 0.0 ? 1e-9 : ph;
			const float x = static_cast<float>(ph);
			float y;
			switch (stepOf(i ? K_L2SHAPE : K_L1SHAPE)) {
				case LS_TRI: y = x < 0.5f ? 4.f * x - 1.f : 3.f - 4.f * x; break;
				case LS_SAW: y = 1.f - 2.f * x; break;
				case LS_SQUARE: y = x < 0.5f ? 1.f : -1.f; break;
				case LS_SH:
					if (wrapped)
						v.lfoHeld[i] = 2.f * v.unit() - 1.f;
					y = v.lfoHeld[i];
					break;
				default: y = std::sin(6.2831853f * x); break;
			}
			out[dest] += y * v.knobOf(s, i ? K_L2AMT : K_L1AMT);
		}
		if (de != MD_OFF) {  // the AD envelope
			if (v.menvStage == 0) {
				v.menv += dt / std::max(0.001f, attackSeconds(v.knobOf(s, K_MEATT)));
				if (v.menv >= 1.f) {
					v.menv = 1.f;
					v.menvStage = 1;
				}
			}
			else
				v.menv *= std::exp(-dt * 6.9f / decaySeconds(v.knobOf(s, K_MEDEC)));
			out[de] += v.menv * v.knobOf(s, K_MEAMT);
		}
		if (dt > 0.f)
			v.penv *= std::exp(-dt * 6.9f / fdecaySeconds(v.knobOf(s, K_PEDEC)));
		// The ranges: PITCH +/-12 st (the pitch envelope its own), START and the
		// loop's start +/-50 % of the region, CUTOFF and PAN the whole way, GRAIN
		// +/-2 octaves of length, INSERT the dose, LEVEL down to silence (or +100 %).
		v.mPitch = out[MD_PITCH] * 12.f + pe * v.penv;
		v.mStart = out[MD_START] * 0.5f;
		v.loopMod = v.mStart;
		v.mCut = out[MD_CUTOFF];
		v.mGrain = out[MD_GRAIN];
		v.mPan = out[MD_PAN];
		v.mIns = out[MD_INSERT];
		v.mLevel = out[MD_LEVEL];
	}
	void updateVoice(Voice& v, const Sound& s) {
		modulate(v, s);  // (graine3)
		// The filter: CUTOFF (ENERGY above the middle opens it, VEL>FLT closes the
		// soft hits), its envelope from open down to it (F.ENV: muffles after the hit).
		float c = v.knobOf(s, K_CUTOFF) + energyFlt * 0.35f - v.knobOf(s, K_VELFLT) * velDark(v.vel) * 0.5f + v.mCut + v.varCut;
		float fe = v.knobOf(s, K_FENV);
		v.fenvSus = clamp01(v.knobOf(s, K_FSUS));  // (29/12)
		float base = clamp01(c);
		float eff = filterAt(base, fe, v.fenv);
		float reso = v.knobOf(s, K_RESO);
		// (graine2) TYPE: GRAINE's own here (0), FORET's on the slot's chain.
		int ft = static_cast<int>(std::lround(v.knobOf(s, K_FTYPE)));
		v.ftype = ft < 0 ? 0 : (ft >= kFilterTypes ? kFilterTypes - 1 : ft);
		v.slotCut = clamp01(eff);
		v.slotReso = clamp01(reso);
		v.slotDown = clamp01(v.knobOf(s, K_DOWNSMP));
		v.slotLow = v.knobOf(s, K_EQLOW);
		v.slotHigh = v.knobOf(s, K_EQHIGH);
		v.filterOn = v.ftype == 0 && (eff < 0.995f || reso > 0.02f);
		if (v.filterOn) {
			float fc = cutoffHz(clamp01(eff));
			fc = fc > 0.45f * sr ? 0.45f * sr : fc;
			float g = std::tan(3.14159265f * fc / sr);
			float k = 2.f - 1.94f * clamp01(reso);
			v.a1 = 1.f / (1.f + g * (g + k));
			v.a2 = g * v.a1;
			v.a3 = g * v.a2;
		}
		float lc = v.knobOf(s, K_LOWCUT);
		v.hpCoef = lc > 0.001f ? 1.f - std::exp(-6.2831853f * lowcutHz(lc) / sr) : 0.f;
		v.drive = v.knobOf(s, K_DRIVE);
		v.driveNorm = v.drive > 0.001f ? 1.f / std::tanh(1.f + 7.f * v.drive) : 1.f;
		{  // (graine2) the TYPE of DRIVE
			int dt = core::drive::clampType(static_cast<int>(std::lround(v.knobOf(s, K_DTYPE))));
			if (dt != v.dtype) {
				v.dtype = dt;
				v.dst[0].reset();
				v.dst[1].reset();
			}
			if (dt != core::drive::DT_SOFT && v.drive > 0.001f)
				v.dset.set(dt, v.drive, sr);
		}
		{  // (29/12) the drive's place, the fold
			namespace sh = core::shape;
			const int place = static_cast<int>(std::lround(v.knobOf(s, K_DPLACE)));
			const bool late = place == 2 && v.ftype > 0, after = place == 2 && !late;  // after GRAINE's own filter: here (its level held, ITS OWN's is not)
			v.ownDriveTo = place > 0 ? 0.f : 1.f;
			if (v.ownDrive < 0.f)
				v.ownDrive = v.ownDriveTo;
			const bool before = v.knobOf(s, K_FPLACE) < 0.5f;
			const float fold[5] = {v.knobOf(s, K_FOLD), v.knobOf(s, K_FSYM), v.knobOf(s, K_FLEVEL), v.knobOf(s, K_FVEL), v.knobOf(s, K_FLDTYPE)};
			for (int p = 0; p < 2; p++) {
				sh::Set& x = p ? v.lateSet : v.preSet;
				const bool here = before == (p == 0);
				x.v[sh::SH_DRIVE] = (p ? late : place > 0 && !late) ? v.drive : 0.f;
				x.v[sh::SH_DTYPE] = static_cast<float>(v.dtype);
				x.v[sh::SH_DPLACE] = p || after ? 1.f : 0.f;
				x.v[sh::SH_FPLACE] = static_cast<float>(p);
				x.v[sh::SH_FOLD] = here ? fold[0] : 0.f;
				x.v[sh::SH_FSYM] = fold[1];
				x.v[sh::SH_FLEVEL] = here ? fold[2] : 0.f;
				x.v[sh::SH_FVEL] = here ? fold[3] : 0.f;
				x.v[sh::SH_FTYPE] = fold[4];
			}
		}
		float cr = v.knobOf(s, K_CRUSH);
		v.crushStep = cr > 0.001f ? std::pow(2.f, -(15.f - 12.f * cr)) : 0.f;
		float pan = v.knobOf(s, K_PAN) + v.mPan;  // (graine3) MOD
		pan = pan < -1.f ? -1.f : (pan > 1.f ? 1.f : pan);
		float lvl = v.knobOf(s, K_LEVEL);
		float velG = 1.f - v.knobOf(s, K_VEL) * (1.f - v.vel);
		float g = lvl * velG * v.varGain * std::max(0.f, 1.f + v.mLevel);  // (graine3) MOD
		v.gainL = g * std::sqrt(0.5f * (1.f - pan)) * 1.41421356f;
		v.gainR = g * std::sqrt(0.5f * (1.f + pan)) * 1.41421356f;
		if (v.gainFresh) {
			v.gainFresh = false;
			v.nowL = v.gainL;
			v.nowR = v.gainR;
		}
		v.sendA = v.knobOf(s, K_SENDA);
		v.sendB = v.knobOf(s, K_SENDB);
		// (graine3) GRAIN: Arbhar's laws. G.SIZE = its Length (4 ms .. 0.75 s at the
		// middle .. 3 s), G.DENS = the grains that overlap (2 .. 44: Intensity),
		// G.SPRAY = how far behind the head (up to 2 s, Arbhar's bias), G.WIN its
		// window, G.DEV its deviation (random to the left, intervals to the right).
		v.grainOn = !v.synced && v.kind != VK_DISC && v.kind != VK_ELAST && v.knobOf(s, K_GRAIN) > 0.5f;
		if (v.grainOn) {
			const double fr = v.buf->rate;
			float size = v.knobOf(s, K_GSIZE), dens = v.knobOf(s, K_GDENS);
			v.gSize = std::max(32.0, static_cast<double>(arbhar::lengthSeconds(size)) * sr * std::pow(4.0, static_cast<double>(v.mGrain)));
			const double n = std::min(static_cast<double>(Voice::kGrains) * 0.7, 2.0 * std::pow(22.0, static_cast<double>(clamp01(dens))));
			v.gInterval = v.gSize / n;
			v.gSprayKnob = clamp01(v.knobOf(s, K_GSPRAY));
			v.gSpray = 2.0 * fr;
			v.gSpeed = v.knobOf(s, K_GSPEED);
			v.gSpread = clamp01(v.knobOf(s, K_GSPREAD));
			v.gMix = clamp01(v.knobOf(s, K_GMIX));
			v.gWin = clamp01(v.knobOf(s, K_GWIN));
			v.gDev = clamp01(v.knobOf(s, K_GDEV));
			v.gRev = clamp01(v.knobOf(s, K_GREV));
			const int row = arbhar::WindowTable::rowOf(v.gWin);
			v.gNorm = static_cast<float>(1.0 / std::sqrt(std::max(0.05, n * static_cast<double>(grainWindows().meanSquare[row]))));
			// START turned while the cloud plays: the head goes there (a voice scanned).
			const float st = clamp01(v.knobOf(s, K_START));
			if (v.cue < 0 && v.mode != M_SLICE && v.gStartAt >= 0.f && std::fabs(st - v.gStartAt) > 1e-4f) {
				const double len = static_cast<double>(v.buf->frames);
				const double nf = st * len;
				if (nf < v.to - 64.0) {
					v.from = nf;
					v.pos = nf;
				}
			}
			v.gStartAt = st;
			float tune = v.knobOf(s, K_TUNE) + v.knobOf(s, K_FINE) + keyShift[v.slot] + v.xsemis + v.mPitch + v.varSemi + v.knobOf(s, K_GPITCH);
			v.gRate = fr / sr * std::pow(2.0, (tune + (v.mode == M_NOTES ? v.semis : 0.f)) / 12.0);
		}
		if (!v.synced && v.loop)  // (graine3) the loop's knobs as they turn
			loopShape(v, s);
		if (v.synced)  // (lot 20)
			v.seam.set(*v.buf, v.from, v.to);
		else if (v.loop && !v.grainOn)
			v.seam.set(*v.buf, v.fancy ? v.loopA : v.from, v.fancy ? v.loopB : v.to);
		// Live tune: NOTES and the free modes follow TUNE as it turns.
		if (!v.synced) {
			const double fileRate = v.buf->rate / static_cast<double>(sr);
			float tune = v.knobOf(s, K_TUNE) + v.knobOf(s, K_FINE) + keyShift[v.slot] + v.xsemis + v.mPitch + v.varSemi;
			double r = fileRate * std::pow(2.0, (tune + (v.mode == M_NOTES ? v.semis : 0.f)) / 12.0);
			const bool tempoOn = v.mode == M_SLICE && v.kind != VK_TRANS && v.kind != VK_TAPE && v.kind != VK_DISC && v.kind != VK_ELAST && v.buf->bpm > 0.f && v.buf->loopFrames > 0.0;
			if (tempoOn && static_cast<int>(std::lround(v.knobOf(s, K_SYNC))) == SY_VARI)
				r *= static_cast<double>(bpm) / v.buf->bpm;
			v.rateTarget = r;
			if (v.keep)  // (graine3)
				v.timeRate = fileRate * (tempoOn && static_cast<int>(std::lround(v.knobOf(s, K_SYNC))) != SY_FREE ? static_cast<double>(bpm) / v.buf->bpm
				                         : 1.0 / cyclic::stretchTimes(v.knobOf(s, K_STRETCH)));  // (moteurs) STRETCH off the tempo
		}
		else {
			const double fileRate = v.buf->rate / static_cast<double>(sr);
			v.headStep = static_cast<double>(bpm) / v.buf->bpm * fileRate;
			v.flip = (v.knobOf(s, K_REVERSE) > 0.5f) != v.reverse;
			if (v.stretch || v.keep) {
				float tune = v.knobOf(s, K_TUNE) + v.knobOf(s, K_FINE) + keyShift[v.slot] + v.xsemis + v.mPitch;
				v.rate = fileRate * std::pow(2.0, tune / 12.0);
			}
			else
				v.rate = v.headStep;
		}
		if (v.cyc) {  // (moteurs)
			v.cycLen = cyclic::cycleOut(v.knobOf(s, K_CYCLEN), sr, v.buf->noteHz * (v.synced ? v.rate : v.rateTarget) * sr / v.buf->rate);
			v.cycXf = v.knobOf(s, K_CYCXF);
			v.cycPer = cyclic::lengthSamples(v.knobOf(s, K_CYCLEN)) <= 0.f && v.buf->noteHz > 0.0 ? v.buf->rate / v.buf->noteHz : 0.0;
		}
		if (v.kind != VK_OFF)
			updateKind(v, s);
	}

	/// (moteurs) The settings of VOICE, at the control rate.
	void updateKind(Voice& v, const Sound& s) {
		const double fileRate = v.buf->rate / static_cast<double>(sr);
		if (v.kind == VK_TRANS) {
			v.twPos = v.knobOf(s, K_WPOS);
			v.twStep = transwave::scanOf(v.knobOf(s, K_WSCAN)) * fileRate;
			v.twSmooth = clamp01(v.knobOf(s, K_WSMTH));
			v.twEven = clamp01(v.knobOf(s, K_WEVEN));
			return;
		}
		if (v.kind == VK_TAPE) {
			v.tp.set(v.knobOf(s, K_TSOFT), clamp01(v.knobOf(s, K_TWOW)), v.knobOf(s, K_TTONE), v.knobOf(s, K_TLEN), sr);
			if (v.stage < 3)  // let go: the spring has it
				tapes.keep(v.tapeId, v.tp.played, clock);
			return;
		}
		if (v.kind == VK_DISC) {  // (hiphop) D.HAND and a MOD on START move the record
			v.dv.set(v.knobOf(s, K_DSPAN), v.knobOf(s, K_DWEIGHT), static_cast<int>(std::lround(v.knobOf(s, K_DFADER))), disc::kHand * (v.knobOf(s, K_DHAND) + v.mStart));
			v.discTime = v.knobOf(s, K_DTIME);
			return;
		}
		if (v.kind == VK_ELAST) {  // (puces)
			v.elStep = elastic::timeOf(v.knobOf(s, K_ETIME)) * fileRate * (v.reverse ? -1.0 : 1.0);
			v.elForm = fileRate * std::pow(2.0, static_cast<double>(v.knobOf(s, K_EFORM)) / 12.0);
			v.elPer = elastic::periodsOf(v.knobOf(s, K_ESIZE));
			v.elFlat = clamp01(v.knobOf(s, K_EFLAT));
			v.elTrack = clamp01(v.knobOf(s, K_ETRACK));
			return;
		}
		v.cl.sp = v.kind == VK_SP;  // (hiphop)
		const float cr = v.knobOf(s, K_CRATE);
		v.cl.set(v.kind == VK_LM1, clocked::inOf(v.knobOf(s, K_CIN)), v.buf->peak * 32767.f, v.cl.sp ? clocked::spStored(cr) : clocked::rateOf(cr), v.buf->rate, sr);
		const float cf = clamp01(v.knobOf(s, K_CFILT));
		if (v.cl.sp) {  // its filter does not know the pitch; F.DECAY = how fast it closes
			const float ct = v.knobOf(s, K_CTRACK);
			v.cl.filter(clocked::filterOf(cf) * clocked::spClose(ct, v.fenv), cf >= 0.995f && ct >= 0.995f, sr);
			return;
		}
		const double up = std::max(1e-3, (v.synced && !v.stretch && !v.keep ? v.headStep : v.rate) / fileRate);
		v.cl.filter(clocked::filterOf(cf) * static_cast<float>(std::pow(up, static_cast<double>(clamp01(v.knobOf(s, K_CTRACK))))), cf >= 0.995f, sr);
	}
	/// (moteurs) One sample of TRANSWAV. False: a one-shot at its end.
	bool transSample(Voice& v, float& l, float& r) {
		if (v.twLeft >= 0.0 && (v.twLeft -= 1.0) <= 0.0)
			return false;
		const double span = std::max(1.0, v.to - v.from);
		double at = (static_cast<double>(v.twPos) + v.mStart) * span + v.twAt;
		if (v.reverse)
			at = span - at;  // from the end, back
		if (v.loop) {  // there and back: no leap from the last cycle to the first
			at = std::fmod(at, 2.0 * span);
			if (at < 0.0)
				at += 2.0 * span;
			if (at > span)
				at = 2.0 * span - at;
		}
		at = v.from + std::max(0.0, std::min(span, at));
		v.twAt += v.twStep;
		v.pos = std::max(v.from, std::min(v.to - 1.0, at));  // where the display shows it
		const double hz = v.buf->waves.note * v.rate * penvMul * sr / v.buf->rate;
		float x = v.tw.sample(v.buf->waves, at / v.buf->frames, hz, v.twSmooth, v.twEven, sr);
		if (v.twLeft >= 0.0 && v.twLeft < 0.004 * sr)
			x *= static_cast<float>(v.twLeft / (0.004 * sr));
		l = r = x;
		return true;
	}
	/// (puces) One sample of ELASTIC (Elastic.hpp). False: a one-shot at its end, its last grain gone.
	bool elasticSample(Voice& v, float& l, float& r) {
		const double span = v.to - v.from;
		if (span < 64.0)
			return false;
		double at = (v.elBack ? span : 0.0) + v.elAt + v.mStart * span;
		bool more = true;
		if (v.loop) {  // there and back
			at = std::fmod(at, 2.0 * span);
			if (at < 0.0)
				at += 2.0 * span;
			if (at > span)
				at = 2.0 * span - at;
		}
		else {
			if (v.twLeft >= 0.0 && v.elStep == 0.0)  // the time held: as long as the file
				more = (v.twLeft -= 1.0) > 0.0;
			else if (v.twLeft >= 0.0 || v.elStep != 0.0)
				more = v.elStep >= 0.0 ? (v.elBack ? span : 0.0) + v.elAt < span : (v.elBack ? span : 0.0) + v.elAt > 0.0;
			if (!more && v.gate)
				more = v.mode == M_NOTES;  // a note held stays on the last place
			at = std::max(0.0, std::min(span, at));
		}
		v.elAt = v.loop ? v.elAt + v.elStep : std::max(-span - 1.0, std::min(span + 1.0, v.elAt + v.elStep));
		// The grain whole inside the region: a place held at its very start had half of it cut.
		const double edge = std::min(0.45 * span, v.elPer * (v.buf->noteHz > 0.0 ? 0.5 * v.buf->rate / v.buf->noteHz : 0.0025 * v.buf->rate));
		at = v.from + std::max(edge, std::min(span - edge, at));
		v.pos = at;
		const double fileRate = v.buf->rate / static_cast<double>(sr), rate = v.rate * penvMul, up = rate / fileRate;
		// A file without a note: the pitch is the grains' own.
		const double follow = v.buf->pitch.period > 0.0 ? static_cast<double>(v.elTrack) : 1.0;
		const double form = follow <= 0.0 ? v.elForm : v.elForm * std::pow(std::max(1e-3, up), follow);
		v.el.sample(*v.buf, v.buf->pitch, v.from, v.to, at, rate, form, v.elPer, v.elFlat, more, l, r);
		return more || v.el.sounding();
	}
	// --- (hiphop) DISC (Disc.hpp) -----------------------------------------------------------------
	/// The record of slot `s` that turns now (null: none).
	Voice* discOf(int s) {
		Voice* y = nullptr;
		for (Voice& v : voice)
			if (v.on && v.slot == s && v.kind == VK_DISC && v.fadeStep == 0.f && v.stage < 3 && (!y || v.age > y->age))
				y = &v;
		return y;
	}
	/// The finger on (or off) the record of slot `s`: its move waits, then goes on; the hand's own hit is let go.
	void discHold(int s, bool down) {
		for (Voice& v : voice) {
			if (!v.on || v.slot != s || v.kind != VK_DISC)
				continue;
			v.dv.hand = down;
			v.dv.base = v.dv.strip;
			if (!down && v.dv.own && v.fadeStep == 0.f)
				v.fadeStep = 1.f / std::max(1.f, 0.02f * sr);
		}
	}
	/// The finger moved: `by` of the strip from where it landed.
	void discMove(int s, float by) {
		if (Voice* v = discOf(s))
			v->dv.strip = v->dv.base + static_cast<double>(by) * disc::kStrip;
	}
	bool discSample(Voice& v, float& l, float& r) {
		const double len = v.to - v.from;
		if (len < 64.0)
			return false;
		const int time = std::max(0, std::min(disc::kTimes - 1, static_cast<int>(std::lround(v.discTime))));
		const double samples = static_cast<double>(disc::kTimeBeats[time]) * 60.0 / std::max(20.f, bpm) * sr;
		const bool repeat = v.loop || (v.gate && v.dv.now <= disc::DM_SCRIBBLE);
		const bool goes = v.dv.run1(v.rate * penvMul, v.buf->rate, len, samples, tickPos, repeat, sr);
		const double at = v.reverse ? v.to - 1.0 - v.dv.at : v.from + v.dv.at;
		const double step = std::max(-8.0, std::min(8.0, v.reverse ? -v.dv.step : v.dv.step));
		float g = v.dv.gain();
		if (g > 0.f)
			headRead(*v.buf, at, step, l, r);
		const double left = len - 1.0 - v.dv.at, edge = 0.002 * v.buf->rate;
		if (left < edge)
			g *= static_cast<float>(std::max(0.0, left / edge));
		l *= g;
		r *= g;
		v.dv.moved();
		v.pos = at;
		// Over: 4 ms and what the weight still carries. The hand's own hit: once still (the finger lifted, D.HAND at rest).
		if ((!goes || (!v.dv.hand && (v.dv.own || v.dv.now == disc::DM_HAND) && !v.gate && !v.loop && v.dv.still > 0.7)) && v.fadeStep == 0.f)
			v.fadeStep = 1.f / std::max(1.f, (0.004f + 2.f * v.dv.weight) * sr);
		return true;
	}
	/// One voice, one sample, with its VOICE around it (OFF: voiceSample alone).
	bool voiceHeard(Voice& v, float& l, float& r) {
		if (v.kind == VK_OFF || v.kind == VK_TRANS || v.kind == VK_DISC || v.kind == VK_ELAST)
			return voiceSample(v, l, r);
		if (v.kind == VK_TAPE) {
			if (!v.tp.move(sr) || !voiceSample(v, l, r))
				return false;
			v.tp.head(l, r);
			return true;
		}
		if (!voiceSample(v, l, r))
			return false;
		if (v.grainOn || v.keep || (v.synced && v.stretch))  // a sound already made: held at the clock
			l = v.cl.post(0.5f * (l + r));
		l = r = v.cl.filtered(l);
		return true;
	}
	/// (graine3) The loop's segment and seam from L.DIR, L.START (and its MOD), L.XFADE.
	void loopShape(Voice& v, const Sound& s) const {
		const float ls = clamp01(v.knobOf(s, K_LSTART) + v.loopMod);
		const float lx = v.knobOf(s, K_LXFADE);
		v.ping = v.knobOf(s, K_LOOPDIR) > 0.5f;
		v.fancy = v.loop && (ls > 0.0005f || v.ping || lx > 0.0005f);
		if (!v.fancy)
			return;
		const double span = v.to - v.from;
		if (v.reverse) {
			v.loopA = v.from;
			v.loopB = v.to - ls * span;
		}
		else {
			v.loopA = v.from + ls * span;
			v.loopB = v.to;
		}
		if (v.loopB < v.loopA + 64.0)
			v.loopB = std::min(v.to, v.loopA + 64.0);
		const double len = v.loopB - v.loopA;
		// (TONES, TEXTURE, CYCLIC: their windows cross at the seam already; the fade read the head at the file's own pitch)
		v.xf = v.ping || v.keep ? 0.0 : std::min(static_cast<double>(lx) * len, v.reverse ? v.to - v.loopB : v.loopA - 0.0);
		v.xf = std::max(0.0, std::min(v.xf, len * 0.5));
	}
	/// (graine3) One sample of a loop with its own segment (`fancy`), the head moved.
	void fancyLoopSample(Voice& v, float& l, float& r) {
		const double len = v.loopB - v.loopA;
		const double adv = v.keep ? v.timeRate : v.rate;
		if (v.ping) {
			if (v.dir > 0 && v.pos >= v.loopB) {
				v.pos = std::max(v.loopA, 2.0 * v.loopB - v.pos - 1.0);
				v.dir = -1;
			}
			else if (v.dir < 0 && v.pos < v.loopA) {
				v.pos = std::min(v.loopB - 1.0, 2.0 * v.loopA - v.pos);
				v.dir = 1;
			}
		}
		else if (!v.reverse && v.pos >= v.loopB) {
			v.pos -= len;
			v.wrapped = true;
		}
		else if (v.reverse && v.pos < v.loopA) {
			v.pos += len;
			v.wrapped = true;
		}
		const int sign = v.ping ? v.dir : (v.reverse ? -1 : 1);  // the way the head goes
		if (v.keep)
			v.keepSample(File{v.buf, v.rate}, v.pos, sign * v.rate, l, r);
		else if (v.xf > 1.0 || v.ping)
			v.headSample(v.pos, sign * adv, 0, l, r);  // (corr rythme, C11)
		else  // nothing before the loop to fade into (or L.XFADE at 0): (lot 20) the seam of a plain loop
			seamSample(v, v.loopA, len, v.pos - v.loopA, sign * adv, l, r);
		// The seam: the end fades into what comes before the loop's start (equal power).
		if (v.xf > 1.0 && !v.ping) {
			double t = v.reverse ? (v.loopA + v.xf - v.pos) / v.xf : (v.pos - (v.loopB - v.xf)) / v.xf;
			if (t > 0.0 && t < 1.0) {
				float a, b;
				v.headSample(v.reverse ? v.pos + len : v.pos - len, sign * adv, 1, a, b);
				t = ease(static_cast<float>(t));  // (lot 20) no corner at either end
				const float ga = static_cast<float>(std::cos(t * 1.5707963)), gb = static_cast<float>(std::sin(t * 1.5707963));
				l = l * ga + a * gb;
				r = r * ga + b * gb;
			}
		}
		v.pos += sign * adv;
	}

	// --- the sound --------------------------------------------------------------------------------
	/// Place `p` of a loop of `len` frames read from its end.
	static double mirror(double p, double len) {
		const double m = len - 1.0 - p;
		return m < 0.0 ? m + len : m;
	}
	/// (lot 20) Place `p` of the loop `from` .. `from` + `len` read by the head, its seam in (`v.seam`).
	void seamSample(Voice& v, double from, double len, double p, double step, float& l, float& r) {
		v.headSample(from + p, step, 0, l, r);
		const float w = p > 0.0 ? v.seam.in(p) : 0.f;
		if (w <= 0.f)
			return;
		if (v.seam.pre) {
			float a, b;
			v.headSample(from + p - len, step, 1, a, b);
			l += (a - l) * w;
			r += (b - r) * w;
		}
		else {
			l += v.seam.dl * w;
			r += v.seam.dr * w;
		}
	}
	/// (lot 20) The file as the windows of TONES, TEXTURE and CYCLIC read it, at `step` frames a sample.
	struct File {
		const SlotBuf* b;
		double step;
		void read(double pos, float& l, float& r) const { b->read(pos, step, l, r); }
		float mono(double pos) const { return b->mono(pos); }
	};
	struct Src {
		const SlotBuf* b;
		double from, len;
		bool back = false;  // from its end
		double step = 1.0;  // (lot 20) how fast its reader goes
		const Seam* seam = nullptr;
		void read(double pos, float& l, float& r) const {
			double p = pos;
			if (p < 0.0 || p >= len) {  // (std::fmod gives back what is inside as it is)
				p = std::fmod(pos, len);
				if (p < 0.0)
					p += len;
			}
			if (back)
				p = mirror(p, len);
			b->read(from + p, step, l, r);
			const float w = seam ? seam->in(p) : 0.f;
			if (w > 0.f) {
				if (seam->pre) {
					float x, y;
					b->read(from + p - len, step, x, y);
					l += (x - l) * w;
					r += (y - r) * w;
				}
				else {
					l += seam->dl * w;
					r += seam->dr * w;
				}
			}
		}
		float mono(double pos) const {
			double p = pos;
			if (p < 0.0 || p >= len) {
				p = std::fmod(pos, len);
				if (p < 0.0)
					p += len;
			}
			return b->mono(from + (back ? mirror(p, len) : p));
		}
	};
	/// (lot 20) A voice's first sample `l`, `r`: what of it is a step (the wave cut on its way, not a
	/// front that rises or a noise), and how long the wave takes to come back.
	void frontOf(Voice& v, float l, float r) const {
		v.frontAt = 1.f;
		const SlotBuf& b = *v.buf;
		const double at = v.synced ? v.from + (v.reverse ? mirror(v.head, v.len) : v.head) : v.pos;
		const int from = static_cast<int>(at), way = v.reverse ? -1 : 1;
		if (from < 0 || from >= b.frames)
			return;
		float ml = 0.f, mr = 0.f;
		for (int i = 0; i < 8; i++) {
			const int j = from + way * i;
			if (j < 0 || j >= b.frames)
				continue;
			ml += b.data[static_cast<size_t>(j) * 2] / 8.f;
			mr += b.data[static_cast<size_t>(j) * 2 + 1] / 8.f;
		}
		v.frontL = leastOf(l, ml);
		v.frontR = leastOf(r, mr);
		const float big = std::max(std::fabs(v.frontL), std::fabs(v.frontR));
		if (big < 20.f)
			return;
		const int c = std::fabs(v.frontL) >= std::fabs(v.frontR) ? 0 : 1;
		const float side = c ? v.frontR : v.frontL;
		const int most = static_cast<int>(0.004f * b.rate);
		int n = 4;
		for (; n < most; n++) {
			const int j = from + way * n;
			if (j < 0 || j >= b.frames || side * b.data[static_cast<size_t>(j) * 2 + c] <= 0.f)
				break;
		}
		v.frontAt = 0.f;
		v.frontStep = 1.f / std::max(8.f, std::min(0.008f * sr, 3.f * n * sr / b.rate));
	}
	/// One voice, one sample (int16 units, before the gains). False: it ended.
	bool voiceSample(Voice& v, float& l, float& r) {
		l = r = 0.f;
		if (v.synced) {
			if (v.flip) {
				v.turn -= 1.f / (0.002f * sr);
				if (v.turn <= 0.f) {
					v.turn = 0.f;
					v.flip = false;
					v.reverse = !v.reverse;
					v.mirrorHits();
					v.st.reset();
					v.ts.reset();
					v.cs.reset();
				}
			}
			else if (v.turn < 1.f)
				v.turn = std::min(1.f, v.turn + 1.f / (0.002f * sr));
			if (v.keep) {  // (graine3) TONES / TEXTURE on the tempo
				Src src{v.buf, v.from, v.len, v.reverse, v.rate, &v.seam};
				v.keepSample(src, v.head, v.rate, l, r);
			}
			else if (v.stretch) {
				Src src{v.buf, v.from, v.len, v.reverse, v.rate, &v.seam};
				v.st.sample(src, v.head, v.headStep, v.rate, v.rel, v.nrel, static_cast<int>(v.len), sr, l, r);
			}
			else
				seamSample(v, v.from, v.len, v.reverse ? mirror(v.head, v.len) : v.head, v.reverse && v.clocks() ? -v.headStep : v.headStep, l, r);  // (corr rythme, C11)
			if (v.turn < 1.f) {
				l *= v.turn;
				r *= v.turn;
			}
			v.head += v.headStep;
			if (v.head >= v.len)
				v.head -= v.len;
			return true;
		}
		// Free reading: the glide, the region, the loop.
		if (v.glideCoef < 1.f)
			v.rate += (v.rateTarget - v.rate) * v.glideCoef;
		else
			v.rate = v.rateTarget;
		if (v.kind == VK_TRANS)  // (moteurs)
			return transSample(v, l, r);
		if (v.kind == VK_DISC)  // (hiphop)
			return discSample(v, l, r);
		if (v.kind == VK_ELAST)  // (puces)
			return elasticSample(v, l, r);
		const Voice::RateHold hold(v);  // (moteurs) TAPE: its speed
		const double span = v.to - v.from;
		double left = v.reverse ? v.pos - v.from : v.to - v.pos;
		if (v.grainOn && span < 8.0)
			return false;
		if (left <= 0.0 && !v.fancy && !v.grainOn) {  // (corr 2212) a cloud's head turns or ends below, after its step
			if (!v.loop || span < 8.0)
				return false;
			if (v.reverse)
				v.pos += span;
			else
				v.pos -= span;
			left = v.reverse ? v.pos - v.from : v.to - v.pos;
		}
		if (v.grainOn) {
			grainSample(v, l, r);
			// The head: at G.SPEED (negative: backwards in the region, 0: frozen).
			double step = v.rate * v.gSpeed * (v.reverse ? -1.0 : 1.0);
			v.pos += step;
			// (corr 2212) At the region's end, not looped, the head stays there while the grains
			// fade over 20 ms (the voice was cut dead: a click). A head turned round by a
			// negative G.SPEED comes back at either end (REVERSE went on past END).
			const bool turns = v.loop || v.gSpeed < 0.0;
			if (v.pos < v.from || v.pos >= v.to) {
				if (turns && span > 0.0)
					v.pos += v.pos < v.from ? span : -span;
				else {
					v.pos = v.pos < v.from ? std::min(v.to - 1e-3, v.from + 1.0) : std::max(v.from + 1e-3, v.to - 1.0);
					if (v.fadeStep == 0.f)
						v.fadeStep = 1.f / std::max(1.f, 0.020f * sr);
				}
			}
			return true;
		}
		if (v.fancy) {  // (graine3) a loop of its own
			fancyLoopSample(v, l, r);
			return true;
		}
		// (lot1512 sounddesign) the pitch envelope of MOD:PITCH on the free reading (1 at rest: v.rate as before)
		const double rateNow = penvMul == 1.0 ? v.rate : v.rate * penvMul;
		if (v.keep)  // (graine3) the pitch kept: the windows read at the pitch, the time moves on alone
			v.keepSample(File{v.buf, rateNow}, v.pos, v.reverse ? -rateNow : rateNow, l, r);
		else if (v.loop)  // (lot 20)
			seamSample(v, v.from, span, v.pos - v.from, v.reverse && v.clocks() ? -rateNow : rateNow, l, r);
		else
			v.headSample(v.pos, v.reverse && v.clocks() ? -rateNow : rateNow, 0, l, r);  // (corr rythme, C11) band-limited past a step of 1
		// Declick: the last 3 ms of a region not looped fade out (lot 20: 2, a straight line).
		const double edge = std::min(0.003 * v.buf->rate, 0.1 * span);
		if (!v.loop && left < edge) {
			const float w = ease(static_cast<float>(left / edge));
			l *= w;
			r *= w;
		}
		const double adv = v.keep ? v.timeRate : rateNow;
		v.pos += v.reverse ? -adv : adv;
		return true;
	}

	/// (graine3) GRAIN: the cloud's sample (and the dry head, below G.MIX).
	void spawnGrain(Voice& v) {
		Voice::Grain* g = nullptr;
		for (Voice::Grain& c : v.grain)
			if (c.len == 0.f) {
				g = &c;
				break;
			}
		if (!g)
			return;
		const double span = v.to - v.from;
		double at = v.pos - static_cast<double>(arbhar::sprayOffset(v.gSprayKnob, v.unit())) * v.gSpray * (v.reverse ? -1.0 : 1.0) + v.mStart * span;
		while (span > 1.0 && at < v.from)
			at += span;
		while (span > 1.0 && at >= v.to)
			at -= span;
		// Arbhar's deviation: random to the left of the middle, intervals to the right (a third each: down, none, up).
		float dev = 0.f;
		if (v.gDev < 0.49f)
			dev = arbhar::randomDeviationSpan(v.gDev) * (2.f * v.unit() - 1.f);
		else if (const int stage = arbhar::deviationStage(v.gDev)) {
			int down, up;
			arbhar::deviationInterval(arbhar::QUANT_CHROMATIC, stage, down, up);
			const float u = v.unit();
			dev = u < 1.f / 3.f ? static_cast<float>(down) : (u < 2.f / 3.f ? 0.f : static_cast<float>(up));
		}
		const double rate = v.gRate * std::pow(2.0, dev / 12.0);
		const bool rev = v.unit() < v.gRev;
		g->len = static_cast<float>(v.gSize);
		g->age = 0.f;
		g->rate = (rev != v.reverse) ? -rate : rate;
		g->pos = rev ? at + (g->len - 1.f) * rate : at;  // a reverse grain: the same stretch, backwards
		g->row = arbhar::WindowTable::rowOf(v.gWin);
		g->gain = v.gNorm;
		const float p = (v.unit() - 0.5f) * 2.f * v.gSpread;
		const float a = (p + 1.f) * 0.25f * 3.14159265f;  // equal power, as Arbhar's place()
		g->gl = std::cos(a) * 1.41421356f;
		g->gr = std::sin(a) * 1.41421356f;
	}
	void grainSample(Voice& v, float& l, float& r) {
		if ((v.gClock -= 1.0) <= 0.0) {  // a new grain, the interval jittered (Arbhar's random timing, narrowed: no hole)
			v.gClock += v.gInterval * (0.6 + 0.8 * v.unit());
			spawnGrain(v);
		}
		const arbhar::WindowTable& win = grainWindows();
		float gl = 0.f, gr = 0.f;
		const double span = v.to - v.from;
		for (Voice::Grain& g : v.grain) {
			if (g.len == 0.f)
				continue;
			const float w = win.at(g.row, g.age / g.len) * g.gain;
			float a, b;
			v.buf->read(g.pos, g.rate, a, b);
			gl += a * w * g.gl;
			gr += b * w * g.gr;
			g.pos += g.rate;
			// A grain that runs off the region goes on from its other end.
			if (span > 1.0) {
				if (g.pos >= v.to)
					g.pos -= span;
				else if (g.pos < v.from)
					g.pos += span;
			}
			g.age += 1.f;
			if (g.age >= g.len)
				g.len = 0.f;
		}
		if (v.gMix < 0.999f) {
			float dl, dr;
			v.buf->read(v.pos, v.rate * v.gSpeed, dl, dr);
			l = dl * (1.f - v.gMix) + gl * v.gMix;
			r = dr * (1.f - v.gMix) + gr * v.gMix;
		}
		else {
			l = gl;
			r = gr;
		}
	}

	/// One sample of everything: the sum (volts) and the sends. `kit` = the
	/// settings as they play (MOD, locks of the crossfader in).
	template <class K>
	void process(const K& kit, float& outL, float& outR) {
		outL = outR = 0.f;
		clock++;
		const double ticks = static_cast<double>(bpm) * 0.4 / sr;  // (hiphop) 24 ticks a beat
		tickPos += ticks;
		tickless += ticks;
		sendAL = sendAR = sendBL = sendBR = 0.f;
		for (Pending& p : pending)
			if (p.left >= 0 && p.left-- == 0) {
				p.left = -1;
				if (!notesOff && strike(p.hit, kit) && p.hit.shifted) {  // (corr2 rythme, R1) a roll's next hit: not while muted
					late++;  // told to the surface (MOD, TRIG, FOLLOW), as the hits it plays itself
					lateVel = p.hit.vel;
					lateSemis = p.hit.semis + p.hit.xsemis + keyShift[p.hit.slot];
					lateSlots = static_cast<uint8_t>(lateSlots | (1u << p.hit.slot));
				}
			}
		if (playingVoices == 0) {
			bool any = false;
			for (const Voice& v : voice)
				any = any || v.on;
			for (const SlotFx& f : sfx)  // (graine2) a chain still ringing
				any = any || f.awake;
			if (!any) {
				for (float& lv : slotLevel)
					lv = 0.f;
				duckEnv = 0.f;
				return;
			}
		}
		const bool ctl = control-- <= 0;
		if (ctl) {
			control = 15;
			for (float& lv : slotLevel)
				lv = 0.f;
		}
		if (ctl)
			slotControl(kit);  // (graine2) the slots' chains
		int alive = 0;
		unsigned voiced = 0;  // (graine2) the slots with a voice this sample
		const Voice* newest[kSlots] = {};  // youngest() of each slot, found on the way
		if (mixMoving || audible != 0xFF || notesOff) {  // (graine3) the mutes of Track glide
			mixMoving = false;
			const float step = 1.f / (0.005f * sr);
			dry = static_cast<uint8_t>(dry & ~audible);  // (corr rythme, C14) heard again: the dry cut is over
			// (corr rythme, C14) A loop (LOOP, TOGGLE, a slot in LOOP mode) never
			// ends by itself: muted, it closes in 5 ms as before; a hit rings on.
			uint8_t loops = 0;
			if ((tails && audible != 0xFF) || notesOff)
				for (const Voice& v : voice)
					if (v.on && v.loop)
						loops = static_cast<uint8_t>(loops | (1u << v.slot));
			// (corr2 rythme, R1) Core's musical mute: the hits ring on, a loop fades in 1 s.
			const float loopStep = 1.f / sr;
			for (int si = 0; si < kSlots; si++) {
				const bool heard = (audible >> si) & 1u;
				float want = heard || (tails && !(((dry | loops) >> si) & 1u)) ? 1.f : 0.f;
				float st = step;
				if (notesOff && want > 0.f && !((dry >> si) & 1u) && ((loops >> si) & 1u)) {
					want = 0.f;
					st = loopStep;
				}
				float& g = mixGain[si];
				if (g != want) {
					g = want > g ? std::min(want, g + step) : std::max(want, g - st);
					mixMoving = true;
				}
				if (g < 1.f)
					mixMoving = true;  // closed: looked at until it is open again (all the mutes may be off)
			}
		}
		for (Voice& v : voice) {
			if (!v.on)
				continue;
			const Sound& s = soundAt(kit, v.slot);
			if (ctl) {
				v.moves = moves.count ? &moves : nullptr;
				updateVoice(v, s);
				if (v.level > slotLevel[v.slot])
					slotLevel[v.slot] = v.level;
				if (!v.synced && v.cue < 0 && s.k[K_CUEMODE] > 0.5f && v.fadeStep == 0.f)  // (graine3) CUE
					cueAt[v.slot] = v.pos;
			}
			float l = 0.f, r = 0.f;
			if (v.synced && mixGain[v.slot] == 0.f) {  // a loop muted: its place on the clock goes on, nothing is read
				v.head += v.headStep;
				if (v.head >= v.len)
					v.head -= v.len;
				v.still = true;
			}
			else {
				if (v.still) {  // heard again: its windows start where it is now
					v.still = false;
					v.st.reset();
					v.ts.reset();
					v.cs.reset();
				}
				if (!voiceHeard(v, l, r)) {
					v.on = false;
					continue;
				}
			}
			if (v.front) {  // (lot 20) the first sample: is it away from zero?
				v.front = false;
				frontOf(v, l, r);
			}
			if (v.frontAt < 1.f) {
				const float w = 1.f - ease(v.frontAt);
				l -= v.frontL * w;
				r -= v.frontR * w;
				v.frontAt += v.frontStep;
			}
			l *= 1.f / 32768.f;
			r *= 1.f / 32768.f;
			// Low cut, filter, drive, crush.
			if (v.hpCoef > 0.f) {
				v.hp[0] += v.hpCoef * (l - v.hp[0]);
				v.hp[1] += v.hpCoef * (r - v.hp[1]);
				l -= v.hp[0];
				r -= v.hp[1];
			}
			v.pre.before(l, r, v.preSet, sr, 1.f);  // (29/12)
			if (v.filterOn) {
				float x[2] = {l, r};
				for (int c = 0; c < 2; c++) {
					float v3 = x[c] - v.ic2[c];
					float v1 = v.a1 * v.ic1[c] + v.a2 * v3;
					float v2 = v.ic2[c] + v.a2 * v.ic1[c] + v.a3 * v3;
					v.ic1[c] = 2.f * v1 - v.ic1[c];
					v.ic2[c] = 2.f * v2 - v.ic2[c];
					x[c] = v2;
				}
				l = x[0];
				r = x[1];
			}
			v.pre.after(l, r, v.preSet, sr, 1.f);  // (29/12) DrvPos POST
			const float cleanL = l, cleanR = r;
			if (v.drive > 0.001f && v.ownDrive > 0.f) {
				if (v.dtype != core::drive::DT_SOFT) {  // (graine2) a hard type
					l = v.dst[0].process(l, v.dset);
					r = v.dst[1].process(r, v.dset);
				}
				else {
					float k = 1.f + 7.f * v.drive;
					l = std::tanh(l * k) * v.driveNorm;
					r = std::tanh(r * k) * v.driveNorm;
				}
				if (v.ownDrive < 1.f) {  // (29/12) on its way to another place, or back
					l = cleanL + (l - cleanL) * v.ownDrive;
					r = cleanR + (r - cleanR) * v.ownDrive;
				}
			}
			if (v.ownDrive != v.ownDriveTo) {
				const float step = 1.f / (core::shape::kFadeSeconds * sr);
				v.ownDrive = v.ownDrive < v.ownDriveTo ? std::min(1.f, v.ownDrive + step) : std::max(0.f, v.ownDrive - step);
			}
			if (v.crushStep > 0.f) {
				l = std::round(l / v.crushStep) * v.crushStep;
				r = std::round(r / v.crushStep) * v.crushStep;
			}
			// The envelope.
			switch (v.stage) {
				case 0:
					v.env += v.attackInc;
					if (v.env >= 1.f) {
						v.env = 1.f;
						v.stage = 1;
					}
					break;
				case 1:
					if (v.holdLeft > 0)
						v.holdLeft--;
					if (v.holdLeft == 0)
						v.stage = 2;
					else if (v.holdLeft < 0 && !v.gate && v.decayCoef < 1.f && v.mode != M_LOOP && !v.loop)
						v.stage = 2;  // FREE hold, one-shot, a decay: AD
					else if (v.holdLeft < 0 && v.sustain < 0.999f)
						v.stage = 2;  // (lot 20) held: down to SUSTAIN
					break;
				case 2: {
					const float floor = v.sustain < 0.999f && (v.gate || v.loop || v.mode == M_LOOP) ? v.sustain : 0.f;
					v.env = floor + (v.env - floor) * v.decayCoef;
					break;
				}
				default:
					v.env *= v.releaseCoef;
					break;
			}
			if (v.gateLeft > 0 && --v.gateLeft == 0 && v.stage < 3)
				v.stage = 3;
			if (v.stage >= 2 && v.env < 1e-4f) {
				v.on = false;
				continue;
			}
			if (v.fadeStep > 0.f) {
				v.fade -= v.fadeStep;
				if (v.fade <= 0.f) {
					v.on = false;
					continue;
				}
			}
			if (v.fenvUp > 0.f && v.stage < 3) {  // (29/12) up, then down to its sustain, then to nothing
				v.fenv += v.fenvUp;
				if (v.fenv >= 1.f) {
					v.fenv = 1.f;
					v.fenvUp = 0.f;
				}
			}
			else if (v.stage < 3)
				v.fenv = v.fenvSus + (v.fenv - v.fenvSus) * v.fenvCoef;
			else
				v.fenv *= v.fenvRel;
			float e = v.fade < 1.f ? v.env * ease(v.fade) : v.env;  // (lot 20)
			v.level = e;
			e *= mixGain[v.slot];  // (graine3) Track's mute
			v.nowL += (v.gainL - v.nowL) * gainCoef;
			v.nowR += (v.gainR - v.nowR) * gainCoef;
			float gl = e * v.nowL * kFullScaleVolts, gr = e * v.nowR * kFullScaleVolts;
			float ol = l * gl, orr = r * gr;
			v.lastL = ol;
			v.lastR = orr;
			alive++;
			if (!newest[v.slot] || v.age > newest[v.slot]->age)
				newest[v.slot] = &v;
			SlotFx& sf = sfx[v.slot];
			if (sf.on) {  // (graine2) through the slot's chain, below
				sf.l += ol;
				sf.r += orr;
				sf.awake = true;
				voiced |= 1u << v.slot;
				continue;
			}
			outL += ol;
			outR += orr;
			sendAL += ol * v.sendA;
			sendAR += orr * v.sendA;
			sendBL += ol * v.sendB;
			sendBR += orr * v.sendB;
		}
		if (cutL != 0.f || cutR != 0.f) {  // (lot 20)
			outL += cutL;
			outR += cutR;
			cutToL *= cutCoef;
			cutToR *= cutCoef;
			cutL = cutToL + (cutL - cutToL) * cutCoef;
			cutR = cutToR + (cutR - cutToR) * cutCoef;
			if (std::fabs(cutL) + std::fabs(cutR) < 1e-4f)
				cutL = cutR = cutToL = cutToR = 0.f;
		}
		playingVoices = alive;
		for (int si = 0; si < kSlots; si++)  // (graine2) the chains that run
			if (sfx[si].awake)
				slotSample(si, newest[si], (voiced >> si) & 1u, outL, outR);
		// The duck under the kick (the side-chain bus).
		if (duckDepth > 0.001f) {
			duckEnv = sc > duckEnv ? sc : duckEnv * duckRelCoef;
			float g = duckLaw.of(duckDepth, duckEnv, sr);
			outL *= g;
			outR *= g;
			sendAL *= g;
			sendAR *= g;
			sendBL *= g;
			sendBR *= g;
		}
	}
	// --- (graine2) the slots' chains ------------------------------------------------------------
	/// The youngest voice of slot `s` still sounding (its settings feed the chain), null.
	const Voice* youngest(int s) const {
		const Voice* y = nullptr;
		for (const Voice& v : voice)
			if (v.on && v.slot == s && (!y || v.age > y->age))
				y = &v;
		return y;
	}
	/// Control rate: each slot's chain told what its youngest voice says (or the
	/// slot's knobs with no voice), and whether it is on.
	template <class K>
	void slotControl(const K& kit) {
		for (int si = 0; si < kSlots; si++) {
			SlotFx& f = sfx[si];
			const Sound& so = soundAt(kit, si);
			const Voice* y = youngest(si);
			int ft;
			float cut, reso, down, lo, hi;
			if (y) {
				ft = y->ftype;
				cut = y->slotCut;
				reso = y->slotReso;
				down = y->slotDown;
				lo = y->slotLow;
				hi = y->slotHigh;
			}
			else {
				ft = static_cast<int>(std::lround(so.k[K_FTYPE]));
				ft = ft < 0 ? 0 : (ft >= kFilterTypes ? kFilterTypes - 1 : ft);
				cut = f.cutAt < 0.f ? clamp01(so.k[K_CUTOFF]) : f.cutAt;
				reso = clamp01(so.k[K_RESO]);
				down = clamp01(so.k[K_DOWNSMP]);
				lo = so.k[K_EQLOW];
				hi = so.k[K_EQHIGH];
			}
			const bool eq = std::fabs(lo) > 0.01f || std::fabs(hi) > 0.01f;
			const bool wasOn = f.on;
			if (y) {  // (29/12) no voice: what the last one had, for the tail
				f.lateSet = y->lateSet;
				f.late.vel = y->vel;
			}
			f.on = ft > 0 || down > 1e-4f || eq || ins[si].sounding() || f.lateSet.v[core::shape::SH_DRIVE] > 1e-4f || f.lateSet.folds() || f.late.dr[1].at.in > 0.f || f.late.fo[1].running;
			if (!f.on && !wasOn)
				continue;
			for (foret::TrackChain& c : f.ch)
				c.chooseFilter(ft);
			if (ft > 0 && (cut != f.cutAt || reso != f.resoAt || ft != f.kindAt)) {
				f.cutAt = cut;
				f.resoAt = reso;
				f.kindAt = ft;
				float hz = cutoffHz(cut);
				hz = hz < 20.f ? 20.f : (hz > 0.45f * sr ? 0.45f * sr : hz);
				for (foret::TrackChain& c : f.ch) {  // the coefficients as FORET's Engine sets them
					c.hz = hz;
					c.reso = reso;
					c.trim = foret::TrackChain::filterTrim(ft, reso, hz);
					if (ft == foret::FK_MS20)
						c.peak = ms20::peakFeedback(reso);
					else if (ft != foret::FK_SEM) {
						c.g = std::tan(3.14159265f * hz / sr);
						c.k = ft == foret::FK_NOTCH ? 6.f - 5.f * reso : 2.f - 1.9f * reso;
					}
				}
			}
			const bool dOn = down > 1e-4f;
			for (foret::TrackChain& c : f.ch)
				c.crushOn = dOn;
			if (dOn && down != f.downAt) {
				f.downAt = down;
				for (foret::TrackChain& c : f.ch)
					c.crushCtl.set(virusb::SAT_RATEREDUCER, down, 100.f, 1.f / sr);
			}
			for (foret::TrackChain& c : f.ch)
				c.eqOn = eq;
			if (eq && (lo != f.lowAt || hi != f.highAt)) {
				f.lowAt = lo;
				f.highAt = hi;
				for (foret::TrackChain& c : f.ch) {
					c.lowGain = std::pow(10.f, lo / 20.f);
					c.highGain = std::pow(10.f, hi / 20.f);
				}
			}
		}
	}
	/// One sample of slot `si`'s chain and insert, added to the output and its sends.
	/// `y`: the slot's youngest voice (null: its tail alone, at the sends of its last one).
	void slotSample(int si, const Voice* y, bool voiced, float& outL, float& outR) {
		SlotFx& f = sfx[si];
		if (y) {
			f.sendA = y->sendA;
			f.sendB = y->sendB;
		}
		float l, r;
		if (f.mono && f.l == f.r)  // (graine3) one chain for both sides
			l = r = f.ch[0].process(f.l * (1.f / kFullScaleVolts)) * kFullScaleVolts;
		else if (foret::filterIsBody(f.ch[0].kind)) {  // (lot2012 graine2) a body: one cell (the CPU of 8 slots)
			const float k = 100.f / sr;  // ~10 ms
			f.envL += (std::fabs(f.l) - f.envL) * k;
			f.envR += (std::fabs(f.r) - f.envR) * k;
			const float sum = f.envL + f.envR;
			const float y = f.ch[0].process(0.5f * (f.l + f.r) * (1.f / kFullScaleVolts)) * kFullScaleVolts;
			l = sum > 1e-12f ? y * 2.f * f.envL / sum : y;
			r = sum > 1e-12f ? y * 2.f * f.envR / sum : y;
			f.mono = true;  // the right chain not run: copied from the left before it runs again
		}
		else {
			if (f.mono) {
				f.ch[1] = f.ch[0];
				f.mono = false;
			}
			l = f.ch[0].process(f.l * (1.f / kFullScaleVolts)) * kFullScaleVolts;
			r = f.ch[1].process(f.r * (1.f / kFullScaleVolts)) * kFullScaleVolts;
		}
		f.l = f.r = 0.f;
		f.late.after(l, r, f.lateSet, sr, kFullScaleVolts);  // (29/12)
		core::Insert& in = ins[si];
		if (in.sounding()) {
			insertLocks(in, y, true, si);
			in.pre(l, r);
			in.post(l, r);
			insertLocks(in, y, false);
		}
		if (!std::isfinite(l) || !std::isfinite(r))
			l = r = 0.f;
		outL += l;
		outR += r;
		sendAL += l * f.sendA;
		sendAR += r * f.sendA;
		sendBL += l * f.sendB;
		sendBR += r * f.sendB;
		if (voiced || std::fabs(l) + std::fabs(r) > 1e-5f)
			f.quiet = 0;
		else if (++f.quiet > static_cast<int>(kSlotRest * sr)) {
			f.awake = false;
			f.quiet = 0;
			if (!f.mono) {  // (graine3) asleep after seconds of silence: the twins again (their tails under -100 dB)
				f.ch[1] = f.ch[0];
				f.mono = true;
			}
		}
	}
	/// (graine2, step 4) The insert's dose and main settings as the voice's step
	/// locks them, this sample (`on`), then put back (`!on`, in reverse).
	float* insLockAt[kStepLocks + 8] = {};
	float insLockWas[kStepLocks + 8] = {};
	int insLocked = 0;
	// (graine3, point 11) The MOD and LIVE of the inserts: slot s's dose (0) and
	// main settings (1..5) this sample; NaN = not modulated (the Surface writes them).
	float insMod[kSlots][1 + core::kInsertMain];
	bool insModOn = false;
	Engine() {
		insModClear();
		blKernel();  // (corr rythme, C11) made here, not on the audio thread
		sincTable();  // (lot 20)
	}
	void insModClear() {
		for (auto& a : insMod)
			for (float& x : a)
				x = std::numeric_limits<float>::quiet_NaN();
		insModOn = false;
	}
	void insertLocks(core::Insert& in, const Voice* y, bool on, int si = -1) {
		if (!on) {
			for (int i = insLocked - 1; i >= 0; i--)
				*insLockAt[i] = insLockWas[i];
			insLocked = 0;
			return;
		}
		insLocked = 0;
		if (insModOn && si >= 0 && si < kSlots && in.s.fx != core::IFX_NONE) {  // (graine3) MOD / LIVE of the insert
			const core::InsertSpec& sp = core::insertSpec(in.s.fx);
			for (int n = 0; n <= core::kInsertMain; n++) {
				const float x = insMod[si][n];
				if (x != x)
					continue;
				float* p = nullptr;
				if (n == 0)
					p = &in.s.mix;
				else {
					const int m = sp.main[n - 1];
					if (m < 0 || m >= sp.count || sp.p[m].steps)
						continue;
					p = &in.s.p[in.s.fx][m];
				}
				insLockAt[insLocked] = p;
				insLockWas[insLocked] = *p;
				insLocked++;
				*p = clamp01(x);
			}
		}
		if (!y)
			return;
		if (y->mIns != 0.f && in.s.fx != core::IFX_NONE) {  // (graine3) MOD INSERT: the dose of A
			insLockAt[insLocked] = &in.s.mix;
			insLockWas[insLocked] = in.s.mix;
			insLocked++;
			in.s.mix = clamp01(in.s.mix + y->mIns);
		}
		for (int i = 0; i < kStepLocks; i++) {
			const int k = y->lockK[i];
			if (!isInsLock(k))
				continue;
			const int j = k - kLockIns, n = j % 6;
			const bool b = j >= 6;
			const int fx = b ? in.s.fx2 : in.s.fx;
			if (fx == core::IFX_NONE)
				continue;
			float* p;
			if (n == 0)
				p = b ? &in.s.mix2 : &in.s.mix;
			else {
				const core::InsertSpec& sp = core::insertSpec(fx);
				const int m = sp.main[n - 1];
				if (m < 0 || m >= sp.count || sp.p[m].steps)
					continue;
				p = &in.s.p[fx][m];
			}
			insLockAt[insLocked] = p;
			insLockWas[insLocked] = *p;
			insLocked++;
			*p = lockValue(k, y->lockV[i]);
			(b ? in.lockedB : in.lockedA) = true;  // SLIDE OFF: a lock, not the hand
		}
	}

	/// How loud slot `s` rings (0..1): the pads' light.
	float level(int s) const { return s >= 0 && s < kSlots ? slotLevel[s] : 0.f; }
};

}  // namespace graine
