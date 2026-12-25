#pragma once
// The arpeggiator of CANOPEE, shared (lot2012 arp): CANOPEE's live arpeggio
// (canopee/Arp.hpp names it as before), RACINE's, SPORE's and ATELIER's.
//
// Arp: the keys held (in the order they were played), UP, DOWN, UP+DOWN,
// RANDOM, AS PLAYED or CHORD (all of them on every step), over 1-4 octaves, a
// step of 1/4 to 1/32 (triplets too) of Core's clock, a gate of 5-100 % of the
// step, latch (the keys stay after the hand leaves; a new gesture replaces them).
// (lot2012 arp) And a motif of eight steps (Hydrasynth's, the Virus's
// patterns): each step plays, rests (the melody waits) or strikes 2 or 3 times
// (a ratchet, within the step); a few shapes and one the dice draw.
//
// Pure C++17, fixed arrays, nothing allocated.
#include "StepGrammar.hpp"      // core::LockList (NoteSink)
#include "../machines/Machine.hpp"  // machine::stepStarts: Core's swing

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace arp {

/// (lot2012 arp) The motif: eight steps of 2 bits.
constexpr int kPatSteps = 8;
enum PatStep { PAT_PLAY, PAT_REST, PAT_R2, PAT_R3 };
constexpr int kPatDice = 1 << 16;  // the dice drew it (CANOPEE's GEN draws it again)
inline int patStep(int pat, int i) { return pat == 0 ? PAT_PLAY : (pat >> (2 * (i & 7))) & 3; }
/// The shapes, as the display writes them: x a note, . a rest, 2 / 3 a ratchet.
/// Shape 0 = every step (off); after the last, the dice.
constexpr int kPatShapes = 8;
constexpr const char* kPatShapeText[kPatShapes] = {"xxxxxxxx", "xx.xxx.x", "x.xx.xx.", "x..x..x.", "xxx2xxx2", "x3x.x2x.", "2x.x2x.x", "xxxxxx33"};
inline int patFromText(const char* s) {
	int p = 0;
	for (int i = 0; i < kPatSteps && s && s[i]; i++) {
		const int v = s[i] == '.' ? PAT_REST : s[i] == '2' ? PAT_R2 : s[i] == '3' ? PAT_R3 : PAT_PLAY;
		p |= v << (2 * i);
	}
	return p;
}
/// "xx.xxx.x"; "off" for every step.
inline void patText(int pat, char* out, size_t n) {
	if (!n)
		return;
	if ((pat & 0xFFFF) == 0) {
		std::snprintf(out, n, "off");
		return;
	}
	static const char kC[4] = {'x', '.', '2', '3'};
	size_t i = 0;
	for (; i < static_cast<size_t>(kPatSteps) && i + 1 < n; i++)
		out[i] = kC[patStep(pat, static_cast<int>(i))];
	out[i] = 0;
}
/// The shape `pat` is (0..kPatShapes-1), kPatShapes = drawn by the dice.
inline int patShape(int pat) {
	if (pat & kPatDice)
		return kPatShapes;
	for (int s = 0; s < kPatShapes; s++)
		if (patFromText(kPatShapeText[s]) == pat)
			return s;
	return kPatShapes;
}
/// The dice: the first step plays, about one in five rests, one in eight
/// strikes twice, one in sixteen three times; never all eight plain.
inline int patDraw(uint32_t seed) {
	uint32_t r = seed * 2654435761u + 0x9E3779B9u;
	int p = 0;
	for (int i = 1; i < kPatSteps; i++) {
		r ^= r << 13;
		r ^= r >> 17;
		r ^= r << 5;
		const uint32_t d = (r >> 8) % 100u;
		const int v = d < 20 ? PAT_REST : d < 32 ? PAT_R2 : d < 38 ? PAT_R3 : PAT_PLAY;
		p |= v << (2 * i);
	}
	if (p == 0)
		p = PAT_R2 << (2 * 7);
	return p | kPatDice;
}
/// The next / previous shape; landing on the dice draws from `seed`.
inline int patTurn(int pat, int delta, uint32_t seed) {
	int s = patShape(pat) + (delta > 0 ? 1 : (delta < 0 ? -1 : 0));
	s = s < 0 ? 0 : (s > kPatShapes ? kPatShapes : s);
	return s == kPatShapes ? patDraw(seed) : patFromText(kPatShapeText[s]);
}

/// (final) Core's swing on a step of the arpeggio or the sequence that starts
/// on tick `grid` (a step of a sixteenth or longer): the ticks it waits, as
/// every machine waits (machine::stepStarts, the off-beat sixteenths late by
/// up to half a step). 0 with no swing: the timing of before, exactly.
inline int swingDelay(int64_t grid, int stepTicks, float swing) {
	if (swing <= 0.f || stepTicks < machine::kTicksPerStep || grid < 0 || grid % machine::kTicksPerStep != 0)
		return 0;
	for (int d = 0; d < machine::kTicksPerStep; d++) {
		int64_t sixteenth = 0;
		if (machine::stepStarts(grid + d, swing, sixteenth))
			return sixteenth == grid / machine::kTicksPerStep ? d : 0;
	}
	return 0;
}

constexpr int kRates = 7;
constexpr int kRateTicks[kRates] = {24, 12, 8, 6, 4, 3, 2};  // at 24 ppqn
constexpr const char* kRateNames[kRates] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T"};

enum ArpMode { ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_RANDOM, ARP_PLAYED, ARP_CHORD, ARP_MODES };
constexpr const char* kArpModeNames[ARP_MODES] = {"Up", "Down", "UpDown", "Random", "Played", "Chord"};

/// What the arpeggiator and the sequencer play into.
struct NoteSink {
	virtual ~NoteSink() = default;
	virtual void sinkOn(int note, int velocity) = 0;
	virtual void sinkOff(int note) = 0;
	/// A step of the sequence plays with these locks (nullptr: the sequence
	/// stopped, every lock goes). Pointers into the sequence, valid until the next call.
	virtual void sinkLocks(const core::LockList<8>* locks) { (void) locks; }
	/// (lot 0812F, glisse, G2) Right after sinkLocks: the step slides its locks
	/// to `next` (the next step's) over `ticks` of Core's ticks; nullptr: no slide.
	virtual void sinkGlide(const core::LockList<8>* next, int ticks) {
		(void) next;
		(void) ticks;
	}
	/// (FIX2) HUMAN: the notes of the next sinkOn come `ticks` (0..1) of Core's
	/// tick late (0 = on time). A sink that cannot wait plays them at once.
	virtual void sinkLate(float ticks) { (void) ticks; }
};

struct Arp {
	static constexpr int kMaxKeys = 16;
	static constexpr int kMaxOut = 16;
	bool on = false;
	int mode = ARP_UP;
	int rate = 3;          // 1/16
	float gate = 0.5f;     // of the step
	float gateMod = 0.f;   // a MOD jack (Canopee::modPass), not saved
	/// The gate as it plays: the setting and a MOD jack, 5-100 %.
	float gatePlayed() const {
		float g = gate + gateMod;
		return g < 0.05f ? 0.05f : (g > 1.f ? 1.f : g);
	}
	int octaves = 1;
	bool latch = false;
	int rateShift = 0;     // a rack transition hurrying it (steps of kRates, not saved)
	int fillShift = 0;     // (2026-11-05) FILL held: one rate faster (not saved)
	float swing = 0.f;     // (final) Core's swing, 0..1 (machine::Context), set at each tick
	/// (lot2012 arp) The motif of eight steps (patStep: play, rest, ratchet x2,
	/// x3), 2 bits a step, kPatDice when the dice drew it; 0 = every step
	/// plays, the arpeggio of before exactly.
	int pat = 0;
	int patPos = 0;            // the next step of the motif
	int rCount = 0, rHit = 0, rStep = 0, rLen = 1;  // a ratchet striking
	int64_t rBase = 0;
	int rNote[kMaxOut] = {}, rVel[kMaxOut] = {}, rN = 0;

	int key[kMaxKeys] = {};
	int vel[kMaxKeys] = {};
	int keys = 0;
	bool held[kMaxKeys] = {};  // under the hand (the others: kept by the latch)
	int position = -1;         // in the pattern
	int dir = 1;
	uint32_t rng = 0x1234567u;
	int out[kMaxOut];          // notes sounding now
	int outs = 0;
	int64_t offAt = -1;        // the tick their gate falls

	bool anyHeld() const {
		for (int i = 0; i < keys; i++)
			if (held[i])
				return true;
		return false;
	}
	int find(int note) const {
		for (int i = 0; i < keys; i++)
			if (key[i] == note)
				return i;
		return -1;
	}
	void remove(int i) {
		for (int j = i; j < keys - 1; j++) {
			key[j] = key[j + 1];
			vel[j] = vel[j + 1];
			held[j] = held[j + 1];
		}
		keys--;
	}
	void press(int note, int velocity) {
		// Latched: a new gesture (nothing under the hand) replaces what was kept.
		if (latch && !anyHeld())
			keys = 0;
		int i = find(note);
		if (i < 0) {
			if (keys >= kMaxKeys)
				return;
			i = keys++;
			key[i] = note;
		}
		vel[i] = velocity;
		held[i] = true;
	}
	void release(int note) {
		int i = find(note);
		if (i < 0)
			return;
		if (latch)
			held[i] = false;
		else
			remove(i);
	}
	void setLatch(bool l) {
		latch = l;
		if (!latch)
			for (int i = keys - 1; i >= 0; i--)
				if (!held[i])
					remove(i);
	}
	void clear() {
		keys = 0;
		position = -1;
		patPos = 0;
		rCount = 0;
	}
	void stop(NoteSink& sink) {
		for (int i = 0; i < outs; i++)
			sink.sinkOff(out[i]);
		outs = 0;
		offAt = -1;
	}

	/// The notes of the pattern in order (`n` of them), lowest first for the
	/// sorted modes.
	int pattern(int* notes, int* vels, int room) const {
		int sorted[kMaxKeys], sv[kMaxKeys], n = keys;
		for (int i = 0; i < n; i++) {
			sorted[i] = key[i];
			sv[i] = vel[i];
		}
		if (mode != ARP_PLAYED)
			for (int a = 1; a < n; a++)
				for (int b = a; b > 0 && sorted[b - 1] > sorted[b]; b--) {
					int t = sorted[b];
					sorted[b] = sorted[b - 1];
					sorted[b - 1] = t;
					t = sv[b];
					sv[b] = sv[b - 1];
					sv[b - 1] = t;
				}
		int count = 0;
		int oct = octaves < 1 ? 1 : (octaves > 4 ? 4 : octaves);
		for (int o = 0; o < oct; o++)
			for (int i = 0; i < n && count < room; i++) {
				int note = sorted[i] + 12 * o;
				if (note > 127)
					continue;
				notes[count] = note;
				vels[count] = sv[i];
				count++;
			}
		return count;
	}

	/// A tick of Core's clock (or of CANOPÉE's own when Core is stopped).
	void onTick(int64_t tick, NoteSink& sink) {
		int r = rate + rateShift + fillShift;
		int step = kRateTicks[r < 0 ? 0 : (r >= kRates ? kRates - 1 : r)];
		if (outs > 0 && offAt >= 0 && tick >= offAt)
			stop(sink);
		if (!on) {
			rCount = 0;
			return;
		}
		// (lot2012 arp) A ratchet of the motif: the next strikes of its step.
		if (rCount > 1 && rHit < rCount && keys > 0 && tick == rBase + (static_cast<int64_t>(rHit) * rStep + rCount / 2) / rCount) {
			stop(sink);
			for (int i = 0; i < rN && outs < kMaxOut; i++) {
				out[outs++] = rNote[i];
				sink.sinkOn(rNote[i], rVel[i]);
			}
			offAt = tick + rLen;
			if (++rHit >= rCount)
				rCount = 0;
		}
		// (final) Core's swing: an off-beat sixteenth waits (none: tick % step == 0, as before).
		int64_t grid = tick - ((tick % step) + step) % step;
		if (tick - grid != swingDelay(grid, step, swing))
			return;
		stop(sink);
		rCount = 0;
		if (keys == 0) {
			position = -1;
			patPos = 0;
			return;
		}
		int notes[64], vels[64];
		int n = pattern(notes, vels, 64);
		if (n == 0)
			return;
		// (lot2012 arp) The motif: a rest lets the step go by (the melody
		// waits for the next one), a ratchet strikes the step 2 or 3 times.
		const int what = patStep(pat, patPos);
		if (pat != 0)
			patPos = (patPos + 1) % kPatSteps;
		if (what == PAT_REST)
			return;
		if (mode == ARP_CHORD) {
			for (int i = 0; i < n && outs < kMaxOut; i++) {
				out[outs++] = notes[i];
				sink.sinkOn(notes[i], vels[i]);
			}
		}
		else {
			int at = 0;
			switch (mode) {
				case ARP_DOWN:
					position = position <= 0 || position > n ? n - 1 : position - 1;
					at = position;
					break;
				case ARP_UPDOWN:
					if (n == 1) {
						position = 0;
					}
					else {
						if (position < 0 || position >= n)
							position = 0, dir = 1;
						else {
							position += dir;
							if (position >= n) {
								position = n - 2;
								dir = -1;
							}
							else if (position < 0) {
								position = 1;
								dir = 1;
							}
						}
					}
					at = position;
					break;
				case ARP_RANDOM:
					rng = rng * 1664525u + 1013904223u;
					at = static_cast<int>((rng >> 8) % static_cast<uint32_t>(n));
					position = at;
					break;
				default:  // UP, AS PLAYED
					position = position < 0 || position + 1 >= n ? 0 : position + 1;
					at = position;
					break;
			}
			out[outs++] = notes[at];
			sink.sinkOn(notes[at], vels[at]);
		}
		float g = gatePlayed();
		if (what == PAT_R2 || what == PAT_R3) {
			const int count = what == PAT_R2 ? 2 : 3;
			const int room = step / count < 1 ? 1 : step / count;
			int sub = static_cast<int>(g * static_cast<float>(step) / static_cast<float>(count) + 0.5f);
			rLen = sub < 1 ? 1 : (sub > room ? room : sub);
			offAt = tick + rLen;
			rCount = count;
			rHit = 1;
			rBase = tick;
			rStep = step;
			rN = outs;
			for (int i = 0; i < outs; i++) {
				rNote[i] = out[i];
				rVel[i] = vels[0];
			}
			// The velocities of the notes struck (CHORD: each its own).
			if (mode == ARP_CHORD)
				for (int i = 0; i < outs && i < n; i++)
					rVel[i] = vels[i];
			else
				for (int i = 0; i < n; i++)
					if (notes[i] == out[0])
						rVel[0] = vels[i];
			return;
		}
		int len = static_cast<int>(g * static_cast<float>(step) + 0.5f);
		offAt = tick + (len < 1 ? 1 : (len >= step ? step : len));
		if (g >= 1.f)
			offAt = tick + step;  // legato: the next step lets it go
	}
};

/// (lot2012 arp) The settings of an Arp, as a machine keeps them (Undo, the
/// scenes, the patch): "on mode rate gate octaves latch pat".
struct ArpSettings {
	bool on = false;
	int mode = ARP_UP, rate = 3;
	float gate = 0.5f;
	int octaves = 1;
	bool latch = false;
	int pat = 0;
	void from(const Arp& a) {
		on = a.on;
		mode = a.mode;
		rate = a.rate;
		gate = a.gate;
		octaves = a.octaves;
		latch = a.latch;
		pat = a.pat;
	}
	void write(char* out, size_t n) const {
		std::snprintf(out, n, "%d %d %d %.4f %d %d %d", on ? 1 : 0, mode, rate, static_cast<double>(gate), octaves, latch ? 1 : 0, pat);
	}
	/// A text of write(); false (and the settings of before) when it is not one.
	bool read(const char* s, int modes = ARP_MODES) {
		int o = 0, m = 0, r = 0, oc = 1, l = 0, p = 0;
		float g = 0.5f;
		if (!s || std::sscanf(s, "%d %d %d %f %d %d %d", &o, &m, &r, &g, &oc, &l, &p) != 7)
			return false;
		on = o != 0;
		mode = m < 0 ? 0 : (m >= modes ? modes - 1 : m);
		rate = r < 0 ? 0 : (r >= kRates ? kRates - 1 : r);
		gate = g < 0.05f ? 0.05f : (g > 1.f ? 1.f : g);
		octaves = oc < 1 ? 1 : (oc > 4 ? 4 : oc);
		latch = l != 0;
		pat = p & (0xFFFF | kPatDice);
		return true;
	}
	bool operator==(const ArpSettings& o) const {
		return on == o.on && mode == o.mode && rate == o.rate && gate == o.gate && octaves == o.octaves && latch == o.latch && pat == o.pat;
	}
	bool operator!=(const ArpSettings& o) const { return !(*this == o); }
};

/// (lot2012 arp) The page ARP of RACINE, SPORE and ATELIER (CANOPEE's PAS 3/6
/// in the same order; the motif on encoder 7, as Shift + encoder 7 there).
constexpr const char* kArpPageLabels[8] = {"Arp", "Mode", "Rate", "Gate", "Octaves", "Hold", "Pattern", ""};
constexpr int kArpKeyModes = ARP_CHORD;  // a mono machine: UP .. AS PLAYED (no CHORD)
inline void arpPageValue(const Arp& a, int enc, char* out, size_t n) {
	if (!n)
		return;
	out[0] = 0;
	switch (enc) {
		case 0: std::snprintf(out, n, "%s", a.on ? "on" : "off"); break;
		case 1: std::snprintf(out, n, "%s", kArpModeNames[a.mode < 0 || a.mode >= ARP_MODES ? 0 : a.mode]); break;
		case 2: std::snprintf(out, n, "%s", kRateNames[a.rate < 0 || a.rate >= kRates ? 3 : a.rate]); break;
		case 3: std::snprintf(out, n, "%.0f%%", static_cast<double>(a.gate * 100.f)); break;
		case 4: std::snprintf(out, n, "%d oct", a.octaves); break;
		case 5: std::snprintf(out, n, "%s", a.latch ? "on" : "off"); break;
		case 6: patText(a.pat, out, n); break;
		default: break;
	}
}
/// Encoders 2-7 of the page (`enc` 1-6; 0, on / off, is the machine's: the keys
/// move between the arpeggio and the voice): true when a setting changed.
inline bool arpPageTurn(Arp& a, int enc, int delta, bool fine, int modes, uint32_t seed) {
	const ArpSettings was = [&] { ArpSettings s; s.from(a); return s; }();
	const int dir = delta > 0 ? 1 : (delta < 0 ? -1 : 0);
	switch (enc) {
		case 1: a.mode = a.mode + dir < 0 ? 0 : (a.mode + dir >= modes ? modes - 1 : a.mode + dir); break;
		case 2: a.rate = a.rate + dir < 0 ? 0 : (a.rate + dir >= kRates ? kRates - 1 : a.rate + dir); break;
		case 3: {
			float g = a.gate + 0.95f * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			a.gate = g < 0.05f ? 0.05f : (g > 1.f ? 1.f : g);
			break;
		}
		case 4: a.octaves = a.octaves + dir < 1 ? 1 : (a.octaves + dir > 3 ? 3 : a.octaves + dir); break;
		case 5:
			if (dir != 0)
				a.setLatch(dir > 0);
			break;
		case 6: a.pat = patTurn(a.pat, dir, seed); break;
		default: break;
	}
	ArpSettings now;
	now.from(a);
	return now != was;
}

/// (lot2012 arp) Clock stopped, the arpeggio goes on at Core's tempo, on a
/// clock of its own (as CANOPEE's); running, the machine gives it its ticks.
struct FreeClock {
	double phase = 0.0;
	int64_t tick = 0;
	template <typename F>
	void sample(float bpm, float sampleRate, F&& onTick) {
		if (sampleRate <= 0.f)
			return;
		phase += static_cast<double>(bpm > 20.f ? bpm : 120.f) / 60.0 * 24.0 / static_cast<double>(sampleRate);
		while (phase >= 1.0) {
			phase -= 1.0;
			onTick(tick++);
		}
	}
};

}  // namespace arp
