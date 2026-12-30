#pragma once
// (lot 0312, moteurs) TANPURA: the drone of Indian music as a BRUME engine.
// Pure C++17, no Rack header, nothing allocated after construction (the lines
// are made in the constructor, the UI thread).
//
// Four strings plucked by themselves, one after the other, on Core's tempo
// (RATE: a pluck every 1/8 .. 1/1 of a bar's beat), in the order of the
// instrument: the first string (PA, MA or NI under the tonic: STRING 1), then
// SA, SA, and the low SA an octave under (kharaj). SA is the note of the
// column (its lowest pad held: the root row is Core's tonic), in just
// intonation against it (the fifth 3/2, the fourth 4/3, the seventh 15/8).
//
// Each string is the extended Karplus-Strong of CANOPEE (canopee/CordesDsp.hpp
// tuneString: its losses solved from two decay times, a Thiran fraction so the
// string is in tune) and its bridge, the JAWARI: the string grazes the curved
// bridge on one side (StringLoop::jaw), the buzz that lasts the note; it
// opens a few hundred ms after the pluck (the note "blooms" into its
// harmonics, as the cotton thread under the string makes it). The
// sympathetic strings (SYMP, CordesDsp.hpp SympBank) ring along on SA, PA and
// their octaves. DRIFT: each string wanders a few cents and the hand plucks a
// little early or late. Nothing aliases but what the bridge folds up past the
// top (the loop's lowpass is under it).
//
// The eight encoders (natives): Rate, Jawari, String 1, Damp, Symp, Bright,
// Spread, Drift. BRUME's TIMBRE moves the jawari, POSITION the brightness
// (0.5 = the natives as they are).
#include "../canopee/CordesDsp.hpp"

#include <cmath>
#include <cstdint>

namespace brume {
namespace tanpura {

enum TanpuraN { TP_RATE, TP_JAWARI, TP_STRING1, TP_DAMP, TP_SYMP, TP_BRIGHT, TP_SPREAD, TP_DRIFT, TP_COUNT };
constexpr const char* kRateSteps = "1/8|1/4|1/2|1/1";
constexpr const char* kString1Steps = "PA|MA|NI";
/// A pluck every this many beats.
inline float rateBeats(float v) {
	static const float b[4] = {0.5f, 1.f, 2.f, 4.f};
	int i = static_cast<int>(std::lround(v));
	return b[i < 0 ? 0 : (i > 3 ? 3 : i)];
}
/// The first string against SA: the fifth under (mandra PA), the fourth under (MA), the seventh under (NI).
inline float string1Ratio(float v) {
	static const float r[3] = {0.75f, 2.f / 3.f, 15.f / 16.f};
	int i = static_cast<int>(std::lround(v));
	return r[i < 0 ? 0 : (i > 2 ? 2 : i)];
}

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

/// One string: CANOPEE's loop (its line, Thiran fraction and lowpass, solved by
/// cordes::tuneString) closed through the bridge. The JAWARI: under a
/// threshold that follows the string's own swing, the excursion toward the
/// bridge is pressed back (the loop only loses energy there, it goes up into
/// the partials), and what the bridge took is the buzz it radiates
/// (`buzz`: those clicks, high-passed by the caller).
struct JawString {
	canopee::cordes::Line line;
	canopee::cordes::StringTune t;
	float apX = 0.f, apY = 0.f, lpY = 0.f;
	float env = 0.f, envFall = 0.9993f;
	float buzz = 0.f;
	void make(int size) { line.make(size); }
	void clear() {
		line.clear();
		apX = apY = lpY = env = buzz = 0.f;
	}
	float step(float in, float jaw) {
		float x = line.tap(t.n);
		float y = t.frac * x + apX - t.frac * apY;  // the Thiran
		apX = x;
		apY = y;
		lpY = (1.f - t.lp) * y + t.lp * lpY;
		x = lpY * t.g;
		buzz = 0.f;
		if (jaw > 0.f) {
			float a = std::fabs(x);
			env = a > env ? a : env * envFall;
			float th = env * (1.f - 0.9f * jaw);
			if (x < -th) {
				float over = x + th;  // < 0: how far past the bridge
				float kept = over * (1.f - 0.85f * jaw);
				buzz = over - kept;
				x = -th + kept;
			}
		}
		line.write(x + in + canopee::cordes::kAntiDenormal);
		return x;
	}
};

/// The crests of a pluck rounded under 2.4 V (as BRUME's SUBHARM and STORM), unity below ~1 V.
inline float crest(float x) {
	float u = x * (1.f / 2.4f);
	if (u > 3.f)
		return 2.4f;
	if (u < -3.f)
		return -2.4f;
	float u2 = u * u;
	return 2.4f * u * (27.f + u2) / (27.f + 9.f * u2);
}

struct Tanpura {
	static constexpr int kStrings = 4;
	static constexpr int kSymp = 6;
	static constexpr int kBlock = 32;
	JawString str[kStrings];
	float buzzHp[kStrings] = {}, buzzX[kStrings] = {};
	canopee::cordes::SympBank symp;
	float sr = 48000.f;
	// Per string: its pluck (a raised half-sine pushed into the line), its
	// bloom (the jawari opening), its wander (cents), its pan.
	int pluckLeft[kStrings] = {}, pluckLen[kStrings] = {};
	float pluckAmp[kStrings] = {};
	float bloom[kStrings] = {};
	float wander[kStrings] = {}, wanderTo[kStrings] = {};
	float tunedHz[kStrings] = {}, tunedT60 = -1.f, tunedBright = -1.f, tunedSr = 0.f;
	float sympSa = -1.f;
	int lastStep = 0x7fffffff, nextString = 0;
	float jitter = 0.f;          // the hand's lateness of the next pluck, beats
	int block = 0;
	float level = 0.f;           // the note's amplitude, smoothed
	float dcX[2] = {}, dcY[2] = {};
	uint32_t seed = 0x7A4B0A1u;

	Tanpura() { prepare(48000.f); }
	void prepare(float rate) {
		if (rate == sr && str[0].line.size() > 1) return;
		for (auto& s : str) s = {};
		symp = {};
		for (auto& s : str)
			s.make(static_cast<int>(rate / 14.f) + 8);
		symp.make(rate);
		symp.count = kSymp;
		reset();
	}
	void setSampleRate(float rate) { sr = rate; }
	float uni() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed >> 8) * (1.f / 16777216.f);
	}
	void reset() {
		for (int i = 0; i < kStrings; i++) {
			str[i].clear();
			pluckLeft[i] = 0;
			bloom[i] = 0.f;
			wander[i] = wanderTo[i] = 0.f;
			tunedHz[i] = 0.f;
			buzzHp[i] = buzzX[i] = 0.f;
		}
		symp.clear();
		sympSa = -1.f;
		tunedT60 = tunedBright = -1.f;
		lastStep = 0x7fffffff;
		nextString = 0;
		jitter = 0.f;
		block = 0;
		level = 0.f;
		dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0.f;
	}

	/// The strings tuned to SA = `sa` (Hz), their decay `t60` (s) and colour.
	void tune(int i, float hz, float t60, float bright) {
		using namespace canopee::cordes;
		int maxN = str[i].line.size() - 4;
		while (sr / hz > static_cast<float>(maxN - 8))
			hz *= 2.f;  // past the line's room (a very low note, a high rate): an octave up
		float t60h = t60 * (0.12f + 0.55f * bright);
		str[i].t = tuneString(hz, sr, t60, t60h, 3000.f + 4000.f * bright, 0.f, 0, 0.f, 0.f, maxN, 4);
		str[i].envFall = std::exp(-1.f / (0.03f * sr));
		tunedHz[i] = hz;
	}

	template <class In>
	void process(const In& in, float& l, float& r) {
		using namespace canopee::cordes;
		if (in.sampleRate != sr || tunedSr != in.sampleRate) {
			sr = in.sampleRate;
			tunedSr = sr;
			symp.sr = sr;
			for (float& h : tunedHz)
				h = 0.f;
			sympSa = -1.f;
		}
		const float* n = in.native;
		// The note: the first pad that sounds (the lowest row).
		int row = -1;
		for (int k = 0; k < 8; k++)
			if (in.v[k].amp > 0.f) {
				row = k;
				break;
			}
		float amp = row >= 0 ? in.v[row].amp : 0.f;
		level += (amp - level) * 0.002f;
		if (row < 0 && level < 1e-5f) {  // nothing held and faded out: the strings from rest, nothing run
			if (tunedHz[0] > 0.f)
				reset();
			l = r = 0.f;
			return;
		}
		const float drift = clamp01(n[TP_DRIFT]);
		const float bright = clamp01(n[TP_BRIGHT] + (in.position - 0.5f) * 0.6f);
		const float jaw = clamp01(n[TP_JAWARI] + (in.timbre - 0.5f) * 0.6f);
		const float damp = clamp01(n[TP_DAMP]);
		const float t60 = 14.f * std::pow(0.08f, damp);  // 14 s .. 1.1 s
		// Every block: the tuning (it glides with the note), the wander, the symp.
		if (--block <= 0) {
			block = kBlock;
			if (row >= 0) {
				float sa = in.v[row].hz * std::exp2(in.pitchCents / 1200.f);
				const float ratio[kStrings] = {string1Ratio(n[TP_STRING1]), 1.f, 1.f, 0.5f};
				bool colour = std::fabs(t60 - tunedT60) > 0.01f || std::fabs(bright - tunedBright) > 0.005f;
				for (int i = 0; i < kStrings; i++) {
					// The wander: a slow random walk of a few cents (DRIFT), each string its own.
					if (uni() < 0.02f)
						wanderTo[i] = (uni() * 2.f - 1.f) * 9.f * drift;
					wander[i] += (wanderTo[i] - wander[i]) * 0.01f;
					float hz = sa * ratio[i] * std::exp2(wander[i] * (1.f / 1200.f)) * (i == 2 ? 1.0012f : 1.f);  // the two SA a hair apart (their beat)
					if (colour || tunedHz[i] <= 0.f || std::fabs(hz / tunedHz[i] - 1.f) > 0.0003f)
						tune(i, hz, t60, bright);
				}
				tunedT60 = t60;
				tunedBright = bright;
				// The sympathetic strings: SA, PA and their octaves (MIDI pitches).
				if (sympSa <= 0.f || std::fabs(sa / sympSa - 1.f) > 0.001f) {
					sympSa = sa;
					float m = 69.f + 12.f * std::log2(sa / 440.f);
					const float iv[kSymp] = {0.f, 7.02f, 12.f, 14.04f, 19.02f, 24.f};
					for (int i = 0; i < kSymp; i++)
						symp.tune(i, m + iv[i], 6.f);
				}
			}
		}
		// The plucks on Core's tempo: one string at each step of RATE.
		float step = rateBeats(n[TP_RATE]);
		float pos = in.beat / step - jitter;
		int st = static_cast<int>(std::floor(pos));
		if (st != lastStep) {
			bool first = lastStep == 0x7fffffff;
			lastStep = st;
			if (row >= 0 && amp > 0.f) {
				int i = first ? 0 : nextString;
				nextString = (i + 1) % kStrings;
				// A finger: a round push a fraction of the period long (brighter = shorter).
				float period = sr / (tunedHz[i] > 0.f ? tunedHz[i] : 100.f);
				pluckLen[i] = static_cast<int>(period * (0.4f - 0.34f * bright));
				if (pluckLen[i] < 4)
					pluckLen[i] = 4;
				pluckLeft[i] = pluckLen[i];
				// The level held whatever RATE and DAMP: a string plucked again while it
				// rings piles up (its mean power ~ T60 / the time between its plucks);
				// two thirds of that taken back, so DAMP still thins the drone.
				float between = 4.f * step * 60.f / std::fmax(in.bpm, 20.f);
				float pile = std::pow(13.8f * between / t60, 0.35f) * (1.f / 2.2f);
				pile = pile < 0.25f ? 0.25f : (pile > 3.f ? 3.f : pile);
				pluckAmp[i] = pile * (i == 3 ? 1.1f : (i == 0 ? 0.85f : 0.95f)) * (0.9f + 0.2f * uni() * drift) / std::sqrt(static_cast<float>(pluckLen[i]) / 48.f);
				bloom[i] = 0.f;
			}
			jitter = (uni() * 2.f - 1.f) * 0.06f * drift;  // the hand: a little early or late
		}
		// The strings.
		const float spread = clamp01(n[TP_SPREAD]);
		static const float kPan[kStrings] = {-0.7f, 0.25f, -0.25f, 0.7f};
		const float kBloom = 1.f - std::exp(-1.f / (0.35f * sr));
		float sumL = 0.f, sumR = 0.f, mono = 0.f;
		for (int i = 0; i < kStrings; i++) {
			if (tunedHz[i] <= 0.f)
				continue;
			float x = 0.f;
			if (pluckLeft[i] > 0) {
				float t = 1.f - static_cast<float>(pluckLeft[i]) / static_cast<float>(pluckLen[i]);
				// one whole cycle (no DC left in the loop: a string swings both ways
				// across the bridge) and a breath of the finger's noise
				x = pluckAmp[i] * (std::sin(6.2831853f * t) + 0.3f * bright * (uni() * 2.f - 1.f) * std::sin(3.14159265f * t)) * 0.35f;
				pluckLeft[i]--;
			}
			bloom[i] += (1.f - bloom[i]) * kBloom;
			float y = str[i].step(x, jaw * (0.25f + 0.75f * bloom[i]));
			// The bridge's buzz: what it took from the string, high-passed (its clicks, not their DC).
			float bz = str[i].buzz;
			buzzHp[i] = 0.96f * (buzzHp[i] + bz - buzzX[i]);
			buzzX[i] = bz;
			y += 5.f * jaw * buzzHp[i];
			mono += y;
			float p = kPan[i] * spread;
			sumL += y * (1.f - p);
			sumR += y * (1.f + p);
		}
		// The sympathetic strings answer the four.
		float sy = symp.step(0.02f * mono) * clamp01(n[TP_SYMP]) * 0.3f;
		sumL += sy * (1.f + 0.4f * spread);
		sumR += sy * (1.f - 0.4f * spread);
		// The jawari folds a little DC into the loop: none at the output.
		float xs[2] = {sumL, sumR};
		for (int c = 0; c < 2; c++) {
			float o = xs[c] - dcX[c] + 0.9995f * dcY[c];
			dcX[c] = xs[c];
			dcY[c] = o + kAntiDenormal;
			xs[c] = o;
		}
		const float g = 7.f * level;
		l = crest(xs[0] * g);
		r = crest(xs[1] * g);
		if (!(std::fabs(l) < 50.f && std::fabs(r) < 50.f)) {  // a NaN or a runaway (never measured): the strings from rest
			reset();
			l = r = 0.f;
		}
	}
};

}  // namespace tanpura
}  // namespace brume
