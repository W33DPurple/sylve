#pragma once
// (sons2, breaks) BREAKS CUT ON THEIR HITS. Pure C++17, no Rack header, nothing
// allocated (the caller hands the buffers): RECOLTE runs it on the audio
// thread (RecolteEngine::onsetStep, the take's hits for the time-stretch and
// for FORET), FORET on the UI thread when a file is loaded (Samples.hpp: the
// slices of a break). tests/test_breaks.cpp.
//
//   hits      every attack of a loop: the rise of its log energy in hops of
//             256 frames, kept where it is a local peak above a floor that
//             follows the loop's own strongest rises (a ghost note under a
//             loud tail is one, the ringing of a cymbal is not), at least
//             kHitGapSeconds apart, then moved onto its first frame (the
//             first frame of the hop around it louder than a third of its
//             peak, less a millisecond: the slice starts just before the
//             attack, never in it). Frame 0 is always the first.
//   kinds     what each slice is, for GEN (FORET's breaks): KICK (the darkest
//             of the loop's hits), HAT (the brightest, soft), SNARE (the
//             rest), measured on what each hit brings over the tail before
//             it; with its loudness.
//   tempo     the bars of a loop: the BPM its file name says ("Break Scatty
//             174 bpm", "amen_170"), else the tempo it would have over 1, 2,
//             4 or 8 bars nearest the tempo given; each slice's place on
//             the sixteenths of those bars.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace breakcut {

constexpr int kHop = 256;                 // frames of a hop of the energy
constexpr double kHitGapSeconds = 0.045;  // two hits at least this far apart
constexpr int kMaxHits = 128;             // hits of a loop, at most (a 4-bar break of 32nds)

enum SliceKind : uint8_t { SK_KICK, SK_SNARE, SK_HAT, kSliceKinds };
constexpr const char* kSliceKindNames[kSliceKinds] = {"K", "S", "H"};

/// The log of the energy of a hop: `e` = the mean of the squares of its
/// frames (any scale, the same for the whole loop).
inline float logEnergy(double e) { return static_cast<float>(std::log(1e-12 + e)); }

/// The search of pickHits() below, a little at a time: begin(), then step()
/// until it says true (`count` hits then). A step looks at `hops` hops at
/// most, or moves ONE hit onto its attack (1 500 frames): RECOLTE's audio
/// thread takes one a sample. The same work in the same order whatever the
/// steps: the same hits.
struct HitPicker {
	enum Stage : uint8_t { TOP, RISES, MEAN, STRONG, PEAKS, ATTACKS, ORDER, DONE };
	static constexpr float kClip = 4.f;
	float* lg = nullptr;
	int* out = nullptr;
	int H = 0, frames = 0, maxOut = 0;
	float rate = 0.f;
	Stage stage = DONE;
	int h = 0, m = 1, n = 0, gap = 1, count = 0, lastHop = 0, back = 1;
	float top = 0.f, quiet = 0.f, floor = 0.f, lastVal = 0.f;
	double sum = 0.0, mean = 0.0;

	void begin(float* log, int hops, float sampleRate, int length, int* to, int room) {
		lg = log, H = hops, rate = sampleRate, frames = length, out = to, maxOut = room;
		stage = DONE;
		count = 0;
		if (maxOut <= 0)
			return;
		out[0] = 0;
		count = 1;
		if (H < 4 || frames < kHop * 4)
			return;
		top = -1e30f;
		h = 0;
		stage = TOP;
	}
	template <class Mono>
	bool step(Mono&& mono, int hops) {
		const float* env = lg;
		switch (stage) {
			// The rise of a hop: over the loudest of the hops of the 20 ms before (a
			// kick's low sine beats the energy of a short hop: not a hit); none in
			// what is 40 dB under the loudest hop (the hiss of a silence).
			case TOP: {
				const int end = std::min(H, h + hops);
				for (; h < end; h++)
					top = std::max(top, lg[h]);
				if (h < H)
					break;
				quiet = top - 9.21f;
				m = std::max(1, static_cast<int>(std::ceil(0.02 * rate / kHop)));
				h = H - 1;
				stage = RISES;
				break;
			}
			case RISES: {
				const int end = std::max(-1, h - hops);
				for (; h > end; h--) {
					float past = -1e30f;
					for (int j = std::max(0, h - m); j < h; j++)
						past = std::max(past, lg[j]);
					lg[h] = h == 0 || lg[h] < quiet ? 0.f : std::max(0.f, lg[h] - std::max(past, quiet));
				}
				if (h >= 0)
					break;
				sum = 0.0;
				n = 0;
				h = 1;
				stage = MEAN;
				break;
			}
			// The floor: a fraction of the strong rises (the mean of the rises above
			// their own mean; a rise out of silence counted as 17 dB), never below a
			// rise of 1.3 dB (0.3 in the log of the power: a hat on the tail of a
			// kick; the grain of a noise's decay stays under it).
			case MEAN: {
				const int end = std::min(H, h + hops);
				for (; h < end; h++)
					if (env[h] > 0.f) {
						sum += std::min(kClip, env[h]);
						n++;
					}
				if (h < H)
					break;
				mean = n ? sum / n : 0.0;
				sum = 0.0;
				n = 0;
				h = 1;
				stage = STRONG;
				break;
			}
			case STRONG: {
				const int end = std::min(H, h + hops);
				for (; h < end; h++)
					if (env[h] > mean) {
						sum += std::min(kClip, env[h]);
						n++;
					}
				if (h < H)
					break;
				const double strong = n ? sum / n : mean;
				floor = static_cast<float>(std::max(0.3, 0.12 * strong));
				gap = std::max(1, static_cast<int>(kHitGapSeconds * rate / kHop));
				lastHop = -gap;
				lastVal = 0.f;
				h = 1;
				stage = PEAKS;
				break;
			}
			case PEAKS: {
				const int end = std::min(H, h + hops);
				for (; h < end; h++) {
					float v = env[h];
					if (v < floor || v < env[h - 1] || (h + 1 < H && v < env[h + 1]))
						continue;
					if (h - lastHop < gap) {
						// Too near the one before: the stronger stays.
						if (v > lastVal && count > 1) {
							out[count - 1] = h;
							lastHop = h;
							lastVal = v;
						}
						continue;
					}
					if (count >= maxOut) {
						h = H;  // full (a dense loop of 16 bars): the rest is one slice
						break;
					}
					out[count++] = h;
					lastHop = h;
					lastVal = v;
				}
				if (h < H)
					break;
				back = std::max(1, static_cast<int>(0.0015f * rate));
				h = 1;  // the hit, from here on
				stage = ATTACKS;
				break;
			}
			case ATTACKS:
				if (h < count)
					attack(mono, h++);
				if (h >= count)
					stage = ORDER;
				break;
			case ORDER: {
				// In order, apart, inside.
				int kept = 1;
				int minGap = std::max(1, static_cast<int>(kHitGapSeconds * rate * 0.5));
				for (int k = 1; k < count; k++)
					if (out[k] - out[kept - 1] >= minGap && out[k] < frames - minGap)
						out[kept++] = out[k];
				count = kept;
				stage = DONE;
				break;
			}
			case DONE: break;
		}
		return stage == DONE;
	}
	// Hops to frames, onto the attack: blocks of 32 frames over the hop before
	// and the hop of the rise, the block whose energy rises most over the
	// loudest of the 16 blocks before it (11 ms at 48 kHz: the beat of a low
	// tail is no rise), then its first frame louder than half its peak, less
	// 1.5 ms (the slice starts just before the attack, never in it).
	template <class Mono>
	void attack(Mono&& mono, int k) {
		constexpr int kBlock = 32, kPast = 16;
		int a = std::max(0, (out[k] - 1) * kHop), b = std::min(frames, (out[k] + 1) * kHop);
		float hist[kPast];
		int nh = 0;
		auto blockLog = [&](int at) {
			double e = 0.0;
			for (int i = at; i < at + kBlock && i < frames; i++) {
				double x = mono(i);
				e += x * x;
			}
			return logEnergy(e / kBlock);
		};
		for (int at = std::max(0, a - kPast * kBlock); at + kBlock <= a; at += kBlock)
			hist[nh++ % kPast] = blockLog(at);
		float rises[2 * kHop / kBlock + 2];
		int nb = 0;
		float bestRise = -1e30f;
		for (int at = a; at + kBlock <= b && nb < 2 * kHop / kBlock + 2; at += kBlock) {
			float lgb = blockLog(at);
			float past = -1e30f;
			for (int j = 0; j < std::min(nh, kPast); j++)
				past = std::max(past, hist[j]);
			float r = nh ? lgb - past : lgb;
			rises[nb++] = r;
			bestRise = std::max(bestRise, r);
			hist[nh++ % kPast] = lgb;
		}
		// The first block that rises half as much as the steepest: the attack's
		// start, not its peak.
		int best = out[k] * kHop;
		for (int j = 0; j < nb; j++)
			if (rises[j] >= 0.5f * bestRise) {
				best = a + j * kBlock;
				break;
			}
		float pk = 0.f;
		int e2 = std::min(frames, best + 2 * kBlock);
		for (int i = best; i < e2; i++)
			pk = std::max(pk, std::fabs(static_cast<float>(mono(i))));
		int at = best;
		for (int i = best; i < best + kBlock && i < frames; i++)
			if (std::fabs(static_cast<float>(mono(i))) >= pk * 0.5f) {
				at = i;
				break;
			}
		out[k] = std::max(0, at - back);
	}
};

/// The hits of a loop from the log energy of its hops (`lg`, `H` hops of
/// kHop frames, at `rate`; overwritten: it holds the rises after): first
/// frames, in order, into `out` (room for `maxOut`); the number found (at
/// least 1: frame 0). `mono(i)` = frame i (any scale), used to move each hit
/// onto its attack; `frames` = the loop's length.
template <class Mono>
int pickHits(float* lg, int H, float rate, int frames, Mono&& mono, int* out, int maxOut) {
	HitPicker p;
	p.begin(lg, H, rate, frames, out, maxOut);
	while (p.stage != HitPicker::DONE)
		p.step(mono, H);
	return p.count;
}

/// What the start of the slice from..to of a loop brings (its first 40 ms):
/// the share of its energy below 200 Hz (`low`) and above 5 kHz (`high`), its
/// loudness (peak, 0..1 of `fullScale`).
template <class Mono>
void sliceFeatures(Mono&& mono, int from, int to, float rate, float fullScale, float& low, float& high, float& loud) {
	int n = std::min(to - from, std::max(16, static_cast<int>(0.04f * rate)));
	low = high = loud = 0.f;
	if (n <= 4)
		return;
	// The energy below 200 Hz, above 5 kHz and in all (one-pole filters), in
	// the slice's first 40 ms less what the 20 ms before it had (the tail of
	// the hit before rings on under it: only what the hit brings counts).
	float a = 1.f - std::exp(-6.2831853f * 200.f / rate);
	float ah = 1.f - std::exp(-6.2831853f * std::min(5000.f, 0.4f * rate) / rate);
	int before = std::min(from, static_cast<int>(0.02f * rate));
	float lp = 0.f, lh = 0.f, pk = 0.f;
	double e[2][3] = {};  // [before | slice][all, low, high]
	for (int i = -before - 32; i < n; i++) {
		int at = from + i;
		float x = at >= 0 ? static_cast<float>(mono(at)) : 0.f;
		lp += a * (x - lp);
		lh += ah * (x - lh);
		if (i < -before)
			continue;  // the filters settle
		float hi = x - lh;
		double* d = e[i < 0 ? 0 : 1];
		d[0] += static_cast<double>(x) * x;
		d[1] += static_cast<double>(lp) * lp;
		d[2] += static_cast<double>(hi) * hi;
		if (i >= 0)
			pk = std::max(pk, std::fabs(x));
	}
	loud = fullScale > 0.f ? std::min(1.f, pk / fullScale) : 0.f;
	double scale = before > 0 ? 0.7 * static_cast<double>(n) / before : 0.0;  // the tail, a little lower over the slice
	double nw[3];
	for (int k = 0; k < 3; k++)
		nw[k] = std::max(0.0, e[1][k] - e[0][k] * scale);
	if (nw[0] <= 1e-12)
		for (int k = 0; k < 3; k++)
			nw[k] = e[1][k];
	low = nw[0] > 0.0 ? static_cast<float>(nw[1] / nw[0]) : 0.f;
	high = nw[0] > 0.0 ? static_cast<float>(nw[2] / nw[0]) : 0.f;
}

/// The kinds of the `n` slices of a loop from their features: against the
/// loop's own spread of brightness (high - low), the darkest third KICK, the
/// brightest third HAT (a soft one: a loud bright hit is a snare's crack),
/// SNARE between; clear cases whatever the loop (low over 75 %: a kick, high
/// over 70 %: a hat). A loop whose slices are all alike: by those, then 45 %
/// low and 38 % high (a one-pole keeps 40..60 % of a hat over its corner).
inline void classify(const float* low, const float* high, const float* loud, int n, uint8_t* kind) {
	float lo = 1e9f, hi = -1e9f, top = 0.f;
	for (int k = 0; k < n; k++) {
		float c = high[k] - low[k];
		lo = std::min(lo, c);
		hi = std::max(hi, c);
		top = std::max(top, loud[k]);
	}
	bool spread = n >= 3 && hi - lo > 0.25f;
	float t1 = lo + (hi - lo) * 0.33f, t2 = lo + (hi - lo) * 0.66f;
	for (int k = 0; k < n; k++) {
		float c = high[k] - low[k];
		if (low[k] > 0.75f)
			kind[k] = SK_KICK;
		else if (high[k] > 0.7f)
			kind[k] = SK_HAT;
		else if (spread)
			kind[k] = c < t1 ? SK_KICK : (c > t2 && loud[k] < 0.8f * top) ? SK_HAT : SK_SNARE;
		else
			kind[k] = low[k] > 0.45f ? SK_KICK : high[k] > 0.38f ? SK_HAT : SK_SNARE;
	}
}

/// The BPM a file name says, 0 = none: a number of 60..200 followed by "bpm"
/// (spaces, '_' or '-' between), else a lone number of 60..200 ("amen_170").
inline float bpmOfName(const char* name) {
	if (!name)
		return 0.f;
	size_t len = std::strlen(name);
	float lone = 0.f;
	for (size_t i = 0; i < len; i++) {
		if (!std::isdigit(static_cast<unsigned char>(name[i])) || (i > 0 && std::isdigit(static_cast<unsigned char>(name[i - 1]))))
			continue;
		size_t j = i;
		double v = 0.0;
		while (j < len && std::isdigit(static_cast<unsigned char>(name[j])))
			v = v * 10.0 + (name[j++] - '0');
		if (j < len && name[j] == '.' && j + 1 < len && std::isdigit(static_cast<unsigned char>(name[j + 1]))) {
			double f = 0.1;
			for (j++; j < len && std::isdigit(static_cast<unsigned char>(name[j])); j++, f *= 0.1)
				v += (name[j] - '0') * f;
		}
		if (v < 60.0 || v > 200.0)
			continue;
		size_t k = j;
		while (k < len && (name[k] == ' ' || name[k] == '_' || name[k] == '-'))
			k++;
		if (k + 2 < len && std::tolower(static_cast<unsigned char>(name[k])) == 'b' && std::tolower(static_cast<unsigned char>(name[k + 1])) == 'p' &&
		    std::tolower(static_cast<unsigned char>(name[k + 2])) == 'm')
			return static_cast<float>(v);
		// A lone number, not glued to letters ("amen_170"; "909" is past 200).
		bool alone = (i == 0 || !std::isalpha(static_cast<unsigned char>(name[i - 1]))) && (j >= len || !std::isalpha(static_cast<unsigned char>(name[j])));
		if (alone && lone == 0.f)
			lone = static_cast<float>(v);
	}
	return lone;
}

/// The bars of a loop of `seconds`: from `bpm` (its name's) when known, else
/// the count of 1, 2, 4, 8 bars whose tempo is nearest `around` (inside 70..190
/// when it can). At least 1.
inline int barsOf(double seconds, float bpm, float around = 130.f) {
	if (seconds <= 0.0)
		return 1;
	if (bpm > 0.f) {
		double b = seconds * bpm / 240.0;
		int n = static_cast<int>(std::lround(b));
		return std::max(1, std::min(16, n));
	}
	int best = 1;
	double bestD = 1e9;
	for (int n : {1, 2, 4, 8}) {
		double t = 240.0 * n / seconds;
		double d = std::fabs(std::log(t / around));
		if (t < 70.0 || t > 190.0)
			d += 2.0;
		if (d < bestD) {
			bestD = d;
			best = n;
		}
	}
	return best;
}

/// The sixteenth (0..bars*16-1) a slice starting at `frame` of a loop of
/// `frames` over `bars` lands on (the nearest).
inline int sixteenthOf(int frame, int frames, int bars) {
	if (frames <= 0 || bars <= 0)
		return 0;
	int n = bars * 16;
	int s = static_cast<int>(std::lround(static_cast<double>(frame) * n / frames));
	return std::max(0, std::min(n - 1, s));
}

}  // namespace breakcut
