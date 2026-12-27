#pragma once
// FORÊT — the SAMPLE voice (2026-11-04, "ajoute des samples à FORÊT"). Pure
// C++17, no Rack dependency, nothing allocated or locked on the audio thread.
//
// A track whose VOICE is SAMPLE plays a one-shot file (Samples.hpp loads it,
// off the audio thread; the track holds its id, Engine::sampleId). The voice
// reads the same ten controls as every voice of the library (lib::Controls),
// named by its InstrumentInfo (Library.hpp, sampleInfo()):
//   TUNE     -24 .. +24 semitones, in whole semitones (0.5 = as recorded); a
//            track in Core's key (SCALE) steps through the notes of the key,
//            the sample taken as a C (Scale.hpp); the pitch envelope, the LFO,
//            the pressure and a MOD jack on TUNE bend freely on top (pitch)
//   DECAY    the amp envelope over the sample: at the top (the default) the
//            whole sample as it is; lower, an exponential fall (20 ms .. 5 s)
//   START    where it starts, 0 .. 90 % of the sample (read at the strike)
//   GAIN     -inf .. +12 dB, 0 dB at the middle (the default)
//   VEL      how much the velocity matters (0 = every hit at full level)
//   REVERSE  on above the middle: played from its end (read at the strike)
// Everything after the voice (the track's chain: filter, drive, EQ, amp
// envelope, insert, sends, duck, choke, pan...) is the track's, as for any
// voice. The file is played at its own rate through a 4-point interpolation:
// no copy at the engine's rate, a change of rate costs nothing.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

#include "../../core/Analog.hpp"

namespace foret {

/// (2026-11-05, son) Copies of a sample at half, a quarter and an eighth of
/// its rate, filtered first (a 63-tap windowed sinc, centred: the copies stay in
/// time with the file): a sample tuned up is read from the copy whose band
/// it cannot push past the host's Nyquist, crossfaded with the one above in
/// octaves, so that a hat or a cymbal tuned up does not fold back
/// (Core's "Analog character"). Built when the file is loaded, off the audio
/// thread; about 0.9 times the memory of the file again.
constexpr int kSampleMips = 3;

/// (sons2, breaks) A BREAK: a file cut on its hits (Samples.hpp: the cue
/// points RECOLTE writes, else the hits found when it is loaded,
/// machines/recolte/BreakCut.hpp). SLICE (EXTRA 3 of SAMPLE, a lock a step)
/// plays one of them: below the middle, slice k at (k + 0.5) / 128; from the
/// middle up (its default, every patch of before), the whole file as before.
constexpr int kBreakSlices = 64;
constexpr float kSliceWhole = 0.5f;
/// The slice SLICE `v` asks of a break of `n` slices, -1 = the whole file.
inline int sliceOfValue(float v, int n) {
	if (n < 2 || !(v < kSliceWhole))
		return -1;
	int k = static_cast<int>(std::floor((v < 0.f ? 0.f : v) * 2.f * kBreakSlices));
	return k < 0 ? 0 : (k >= n ? n - 1 : k);
}
/// The value of SLICE that plays slice `k` (-1: the whole file).
inline float sliceValue(int k) { return k < 0 ? kSliceWhole : (static_cast<float>(k) + 0.5f) / (2.f * kBreakSlices); }

/// (lot 0312, percus) SP-1200 (EXTRA 4 of SAMPLE): the file played as the
/// E-mu SP-1200 plays its sounds. Its converter runs at 26.04 kHz on 12 bits,
/// with no filter before it (the aliasing is the sound, as the insert CRUSH's
/// model SP1200 says), and it tunes a sound by reading it faster or slower
/// without interpolation (drop-sample: a sound tuned down grows its steps, the
/// "pitched down" grit of the boom bap). Its eight outputs differ by their
/// filter [SP-1200 Operation Manual, E-mu 1987]: channels 1-2 a dynamic
/// SSM2044 (a 4-pole low pass whose cutoff follows the sound's envelope),
/// 3-6 the same filter fixed, 7-8 none. The figures of the filters (11 kHz,
/// the fall of the dynamic one) are est.
///   OFF  the middle of the knob (every patch of before): the file as before
///   FIX  channels 3-6: the fixed filter        (above the middle)
///   DYN  channels 1-2: the filter that closes  (at the top)
///   RAW  channels 7-8: no filter at all        (below the middle)
/// (hiphop) The three above read the file itself at the pitch: tuned down, new
/// steps come at 26 kHz, not the stored ones again. DROP = the memory of the
/// machine: the file held on 26.04 kHz words first, then the pitch by words
/// skipped or said again (drop-sample, ref/moteurs/sp1200/SOURCES.md). As
/// recorded (TUNE 0) both sound alike. At the two ends of the knob:
///   DROP RAW (the very bottom), DROP FIX, DROP DYN (the very top)
enum SpColor { SP_OFF, SP_FIX, SP_DYN, SP_RAW, SP_DFIX, SP_DDYN, SP_DRAW, kSpColors };
constexpr const char* kSpNames[kSpColors] = {"OFF", "SP FIX", "SP DYN", "SP RAW", "DROP FIX", "DROP DYN", "DROP RAW"};
inline bool spDrops(int c) { return c >= SP_DFIX; }
inline bool spCloses(int c) { return c == SP_DYN || c == SP_DDYN; }
constexpr float kSpOff = 0.5f;
constexpr float kSpRate = 26040.f;
/// The colour of SP-1200 `v` (0..1).
inline int spOfValue(float v) {
	return !(v >= 0.1f) ? SP_DRAW : v < 0.4f ? SP_RAW : v <= 0.6f ? SP_OFF : v <= 0.8f ? SP_FIX : v < 0.95f ? SP_DYN : v < 0.98f ? SP_DFIX : SP_DDYN;
}
/// The value that gives colour `c`.
inline float spValue(int c) {
	static const float at[kSpColors] = {kSpOff, 0.7f, 0.9f, 0.2f, 0.965f, 1.f, 0.05f};
	return at[c < 0 || c >= kSpColors ? 0 : c];
}
/// SP-1200 `v` turned a detent: DROP RAW < RAW < OFF < FIX < DYN < DROP FIX < DROP DYN.
inline float spNudge(float v, int delta) {
	static const int order[kSpColors] = {SP_DRAW, SP_RAW, SP_OFF, SP_FIX, SP_DYN, SP_DFIX, SP_DDYN};
	int c = spOfValue(v), at = 0;
	for (int i = 0; i < kSpColors; i++)
		if (order[i] == c)
			at = i;
	at += delta > 0 ? 1 : -1;
	at = at < 0 ? 0 : (at >= kSpColors ? kSpColors - 1 : at);
	return spValue(order[at]);
}

/// A decoded one-shot: mono (a stereo file summed), at the file's rate. What
/// the voice reads; immutable once published (Samples.hpp).
struct SampleData {
	std::vector<float> data;  // mono, -1..1
	int frames = 0;
	float rate = 48000.f;
	int8_t hat = 0;           // variant::Hat: a closed hat chokes the open ones (AUTO), an open hat is choked
	std::vector<float> mip[kSampleMips];  // (2026-11-05) data at 1/2, 1/4, 1/8 of the rate (buildMips())
	// (sons2, breaks) Its slices when it is a break (nslices >= 2; 0 = a
	// one-shot): first frames, [nslices] = frames; what each is (BreakCut
	// SliceKind) and how loud, the sixteenth it starts on over `bars`.
	int nslices = 0;
	int sliceAt[kBreakSlices + 1] = {};
	uint8_t sliceKind[kBreakSlices] = {};
	uint8_t slice16[kBreakSlices] = {};
	float sliceLoud[kBreakSlices] = {};
	int8_t bars = 0;
	float bpm = 0.f;  // (lot1512 liste, 17) its tempo (its name's "120bpm", a break's bars), 0 = unknown
	bool isBreak() const { return nslices >= 2; }
	bool ok() const { return frames > 1 && static_cast<int>(data.size()) >= frames; }

	/// Allocates: off the audio thread only (the loader).
	void buildMips() {
		// A half-band low pass, 63 taps, Blackman window: flat to 0.21, more
		// than 60 dB down from 0.3 of the rate it is applied at.
		constexpr int kHalf = 31;
		float h[2 * kHalf + 1];
		float sum = 0.f;
		for (int k = -kHalf; k <= kHalf; k++) {
			double x = 0.5 * k, sinc = k == 0 ? 1.0 : std::sin(3.14159265358979 * x) / (3.14159265358979 * x);
			double w = 0.42 + 0.5 * std::cos(3.14159265358979 * k / (kHalf + 1)) + 0.08 * std::cos(2.0 * 3.14159265358979 * k / (kHalf + 1));
			h[k + kHalf] = static_cast<float>(sinc * w);
			sum += h[k + kHalf];
		}
		for (float& v : h)
			v /= sum;
		const std::vector<float>* from = &data;
		int n = frames;
		for (int m = 0; m < kSampleMips; m++) {
			int half = (n + 1) / 2;
			mip[m].assign(static_cast<size_t>(half), 0.f);
			const float* x = from->data();
			for (int j = 0; j < half; j++) {
				float acc = 0.f;
				for (int k = -kHalf; k <= kHalf; k++) {
					int i = 2 * j + k;
					if (i >= 0 && i < n)
						acc += h[k + kHalf] * x[i];
				}
				mip[m][static_cast<size_t>(j)] = acc;
			}
			from = &mip[m];
			n = half;
		}
	}
	size_t mipBytes() const {
		size_t b = 0;
		for (const auto& v : mip)
			b += v.size() * sizeof(float);
		return b;
	}
};

/// The files a machine has loaded, by id (what a track, a scene, an Undo
/// level or a sound of the bank names). Filled off the audio thread
/// (Samples.hpp: SamplePool); the audio thread only reads an id, or empties
/// it when nothing names it any more (the pool frees it then, on the UI side).
constexpr int kSampleSlots = 512;
struct SampleTable {
	std::atomic<SampleData*> slot[kSampleSlots];
	SampleTable() {
		for (auto& s : slot)
			s.store(nullptr, std::memory_order_relaxed);
	}
	const SampleData* get(int id) const { return id >= 0 && id < kSampleSlots ? slot[id].load(std::memory_order_acquire) : nullptr; }
};

/// The SAMPLE voice of a track: one hit at a time (a new hit takes over the
/// one ringing after a 2 ms fade, so that a fast roll does not click).
struct SampleVoice {
	const SampleData* src = nullptr;
	const SampleData* next = nullptr;  // struck while the last one fades out
	bool active = false;
	bool fresh = false;
	bool reverse = false;
	double pos = 0.0;
	float vel = 1.f, nextVel = 1.f;
	float env = 1.f, decAt = -1.f, decCoef = 1.f, srAt = 0.f;
	float fadeIn = 1.f, fadeInc = 1.f;
	float fadeOut = 1.f;       // < 1: fading (a new hit, a choke)
	bool fadingOut = false, choked = false;
	float tuneAt = -1.f, pitchAt = 1e9f, rateAt = 0.f, ratio = 1.f;
	float lastTune = 0.5f, lastDecay = 1.f, lastStart = 0.f, lastGain = 0.5f, lastVelAmt = 0.5f, lastRev = 0.f, lastPitch = 0.f;
	// (sons2, breaks) SLICE: the slice of a break this hit plays (file frames
	// segA..segB; the whole file when it is none), read at the strike.
	float lastSlice = kSliceWhole;
	double segA = 0.0, segB = 0.0;
	int sliceNow = -1;  // the slice this hit plays, -1 = the whole file
	// (lot 0312, percus) SP-1200: its clock, the word it holds, its filter.
	float lastSp = kSpOff;
	int spNow = SP_OFF;
	// (lot1512 liste, 17) SYNC STRETCH: > 0 = the sample's time runs at this speed while
	// its pitch stays (TUNE: the pitch only). Two Hann grains of 60 ms, half a grain apart,
	// each read at the pitch from where the time is when it starts. 0 = as ever.
	float timeScale = 0.f;
	double grainPos[2] = {0.0, 0.0};
	float grainPhase[2] = {0.f, 0.5f};
	// (lot2012 verif) SYNC STRETCH keeps the attacks whole (forward play): a
	// scanner runs ahead of the grains over the file and finds the next attack
	// (a jump of the 0.5 ms energy over the 20 ms energy); no grain reads across
	// it. When the time reaches it, the grains fade out in 1 ms and ONE grain
	// plays it, unwindowed, from 1 ms before (faded in over that ms: the attack
	// itself at full level, once), for 30 ms; it then becomes the falling half
	// of a normal grain and the pair goes on from where the time is: the
	// duration is made up in what follows the attack, not on it.
	bool atkOn = false;
	double atkPos = 0.0, atkStart = 0.0, onsetNext = -1.0, onsetDone = -1.0;
	int atkLeft = 0, scanAt = 0, scanQuiet = 0;
	float oldFade = 1.f, scanF = 0.f, scanS = 0.f, scanAF = 0.f, scanAS = 0.f;
	float spTick = 1.f, spHeld = 0.f, spFEnv = 1.f, spFK = 1.f, spG = 0.f;
	float spLad[4] = {};
	int spCount = 0;
	bool stretchWas = false;  // SYNC STRETCH read the sample before

	/// The hit (audio thread). `s` null or empty: silent (a sample missing).
	void strike(const SampleData* s, float velocity) {
		velocity = velocity < 0.f ? 0.f : (velocity > 1.f ? 1.f : velocity);
		if (active && src) {
			// The hit before fades out over 2 ms, then this one starts. (relecture) Fading already
			// (a closed hat on the same step, two hits within 2 ms): from where it is, not cut.
			next = s;
			nextVel = velocity;
			fadingOut = true;
			choked = false;
			return;
		}
		begin(s, velocity);
	}
	void begin(const SampleData* s, float velocity) {
		src = s && s->ok() ? s : nullptr;
		next = nullptr;
		active = src != nullptr;
		fresh = true;
		vel = velocity;
		env = 1.f;
		fadeOut = 1.f;
		fadingOut = false;
		choked = false;
	}
	/// A choke (the AUTO choke of an open hat): a 3 ms fade.
	void choke() {
		if (!active)
			return;
		next = nullptr;
		fadingOut = true;
		choked = true;
	}
	void stop() {
		active = false;
		src = next = nullptr;
	}

	/// Semitones of TUNE (0.5 = 0), whole ones.
	static float semitones(float tune) { return std::round((tune - 0.5f) * 48.f); }
	/// GAIN: 0..1 -> -inf .. +12 dB (0 dB at 0.5).
	static float gainOf(float g) { return 4.f * g * g; }

	/// One sample. `tune` .. `rev`: the controls (Controls::tune, decay, c1,
	/// c2, x[0], x[1]); `pitch`: octaves added (envelope, LFO, pressure, jack).
	/// `current`: the track still plays SAMPLE (otherwise the hit rings out
	/// with the controls it last had).
	/// (sons2, breaks) `slice`: SLICE (EXTRA 3), the slice of a break the hit
	/// plays (sliceOfValue); a one-shot, or from the middle up: the whole file.
	float step(float tune, float decay, float start, float gain, float velAmt, float rev, float pitch, float sampleRate, bool current,
	           float slice = kSliceWhole, float sp = kSpOff) {
		if (!active)
			return 0.f;
		if (current) {
			lastTune = tune;
			lastDecay = decay;
			lastStart = start;
			lastGain = gain;
			lastVelAmt = velAmt;
			lastRev = rev;
			lastPitch = pitch;
			lastSlice = slice;
			lastSp = sp;
		}
		const SampleData& s = *src;
		if (fresh) {
			fresh = false;
			reverse = lastRev >= 0.5f;
			// (sons2, breaks) A break's slice: START and REVERSE inside it.
			sliceNow = sliceOfValue(lastSlice, s.nslices);
			int a = 0, b = s.frames;
			if (sliceNow >= 0) {
				a = std::max(0, std::min(s.frames - 1, s.sliceAt[sliceNow]));
				b = std::max(a + 1, std::min(s.frames, s.sliceAt[sliceNow + 1]));
			}
			segA = a;
			segB = b;
			float st = (lastStart < 0.f ? 0.f : (lastStart > 1.f ? 1.f : lastStart)) * 0.9f * static_cast<float>(b - a - 1);
			pos = reverse ? static_cast<double>(b - 1) - st : a + st;
			grainPos[0] = grainPos[1] = pos;  // (lot1512 liste, 17)
			grainPhase[0] = 0.f;
			grainPhase[1] = 0.5f;
			atkOn = false;  // (lot2012 verif)
			oldFade = 1.f;
			onsetNext = onsetDone = -1.0;
			scanAt = static_cast<int>(pos);
			scanQuiet = scanAt + static_cast<int>(0.02f * s.rate);  // the start itself: grain 1 plays it whole
			scanF = scanS = 0.f;
			scanAF = 1.f - std::exp(-1.f / (0.0005f * s.rate));
			scanAS = 1.f - std::exp(-1.f / (0.02f * s.rate));
			// From the middle of the sound (START, REVERSE, a slice past the first
			// sixteenth of a break's tail): 1 ms in, no click.
			bool middle = st > 0.f || reverse || a > 0;
			fadeIn = middle ? 0.f : 1.f;
			fadeInc = 1.f / std::max(1.f, 0.001f * sampleRate);
			// (lot 0312, percus) SP-1200: read at the hit (a change of colour
			// takes the next hit), its clock ticks at once, its filter open.
			spNow = spOfValue(lastSp);
			spTick = 1.f;
			spHeld = 0.f;
			spFEnv = 0.35f + 0.65f * vel;  // DYN: a soft hit starts darker (est.)
			float fall = lastDecay >= 0.995f ? 0.35f : 0.02f * std::exp2(8.f * lastDecay) * 0.5f;  // DYN: closes as the sound falls (est.)
			spFK = std::exp(-1.f / (std::max(0.01f, fall) * sampleRate));
			spG = 0.f;
			spCount = 0;
			for (float& l : spLad)
				l = 0.f;
			stretchWas = timeScale > 0.f && spNow == SP_OFF;
		}
		const bool stretching = timeScale > 0.f && spNow == SP_OFF;
		if (stretching != stretchWas) {  // (relecture) STRETCH turned on while it sounds: the grains from here
			stretchWas = stretching;
			if (stretching) {
				grainPos[0] = grainPos[1] = pos;
				grainPhase[0] = 0.f;
				grainPhase[1] = 0.5f;
				atkOn = false;
				oldFade = 1.f;
				onsetNext = -1.0;
				scanAt = static_cast<int>(pos);
			}
		}
		if (sampleRate != srAt) {
			srAt = sampleRate;
			decAt = -1.f;
			tuneAt = -1.f;
		}
		if (lastTune != tuneAt || lastPitch != pitchAt || s.rate != rateAt) {
			tuneAt = lastTune;
			pitchAt = lastPitch;
			rateAt = s.rate;
			ratio = s.rate / sampleRate * std::exp2(semitones(lastTune) / 12.f + lastPitch);
		}
		if (lastDecay != decAt) {
			decAt = lastDecay;
			decCoef = lastDecay >= 0.995f ? 1.f : std::exp(-6.9f / (0.02f * std::exp2(8.f * lastDecay) * sampleRate));
		}
		// 4-point Hermite at pos.
		int i = static_cast<int>(std::floor(pos));
		if (i < 0 || i > s.frames - 1 || (sliceNow >= 0 && (pos < segA || pos >= segB))) {
			finish();
			return 0.f;
		}
		// (sons2, breaks) The last 2 ms of a slice fade out (its end is just
		// before the next hit: no click, nothing of the next attack); played
		// backwards, its first 2 ms.
		float edge = 1.f;
		if (sliceNow >= 0) {
			double room = reverse ? pos - segA : segB - pos;
			double fade = 0.002 * s.rate;
			if (room < fade)
				edge = static_cast<float>(room / fade);
		}
		float y;
		if (timeScale > 0.f && spNow == SP_OFF) {  // (lot1512 liste, 17) SYNC STRETCH
			const float inc = 1.f / (0.06f * sampleRate);
			const double pre = 0.001 * s.rate;  // (lot2012 verif) the attack grain starts 1 ms early
			// Forward, and not tuned up past twice the time's speed (there a grain reads far
			// ahead of the time: the pair as before). Half time at the pitch is in.
			const bool guard = !reverse && ratio < 2.01f * timeScale;
			if (guard) {
				scanOnsets(s, pos, pos + 0.06 * sampleRate * ratio + 0.01 * s.rate);
				if (!atkOn && onsetNext >= 0.0 && pos > onsetNext + 4.0 * pre)
					onsetNext = -1.0;  // passed while unguarded: let it be
				if (!atkOn && onsetNext >= 0.0 && pos >= onsetNext - pre) {
					atkOn = true;
					atkStart = atkPos = std::max(sliceNow >= 0 ? segA : 0.0, onsetNext - pre);
					atkLeft = static_cast<int>(0.03f * sampleRate);
					onsetDone = onsetNext;
				}
			}
			y = 0.f;
			if (oldFade > 0.f) {
				const double fl = 0.0005 * s.rate;
				for (int g = 0; g < 2; g++) {
					const float w = std::sin(3.14159265f * grainPhase[g]);
					double gp = grainPos[g];
					if (sliceNow >= 0)
						gp = gp < segA ? segA : (gp > segB - 1 ? segB - 1 : gp);
					float lim = 1.f;  // (lot2012 verif) silent before an attack still to come
					if (guard && onsetNext >= 0.0 && onsetNext != onsetDone) {
						const double room = onsetNext - pre - gp;
						lim = room <= 0.0 ? 0.f : (room >= fl ? 1.f : static_cast<float>(room / fl));
					}
					y += w * w * lim * oldFade * hermite(s.data.data(), s.frames, gp);
					grainPos[g] += reverse ? -ratio : ratio;
					grainPhase[g] += inc;
					if (grainPhase[g] >= 1.f) {
						grainPhase[g] -= 1.f;
						grainPos[g] = grainAligned(s, pos, grainPos[1 - g]);  // the next grain starts where the time is
					}
				}
				if (atkOn)
					oldFade = std::max(0.f, oldFade - 1.f / (0.001f * sampleRate));
			}
			if (atkOn) {  // (lot2012 verif) the attack, one grain
				double ap = atkPos;
				if (sliceNow >= 0)
					ap = ap < segA ? segA : (ap > segB - 1 ? segB - 1 : ap);
				const double in = (atkPos - atkStart) / pre;
				y += (in >= 1.0 ? 1.f : static_cast<float>(in)) * hermite(s.data.data(), s.frames, ap);
				atkPos += ratio;
				if (--atkLeft <= 0) {
					// It becomes the falling half of grain 0; grain 1 starts where the time is.
					atkOn = false;
					grainPos[0] = atkPos;
					grainPhase[0] = 0.5f;
					grainPhase[1] = 0.f;
					grainPos[1] = std::max(grainAligned(s, pos, atkPos), onsetDone + pre);
					oldFade = 1.f;
					onsetNext = -1.0;
				}
			}
			pos += (reverse ? -1.0 : 1.0) * static_cast<double>(s.rate / sampleRate * timeScale);
		}
		else if (spNow != SP_OFF)
			y = spRead(s, sampleRate);  // (lot 0312, percus)
		else if (ratio > 1.001f && !s.mip[0].empty() && core::analogOn()) {
			// (2026-11-05, son) Tuned up: the copies at a lower rate, crossfaded
			// in octaves (kSampleMips).
			if (ratio != mipRatioAt) {
				mipRatioAt = ratio;
				float l = std::log2(ratio);
				mipLevel = std::min(static_cast<int>(l), kSampleMips);
				mipFrac = mipLevel >= kSampleMips ? 0.f : l - static_cast<float>(mipLevel);
			}
			y = level(s, mipLevel, pos);
			if (mipFrac > 0.f)
				y += mipFrac * (level(s, mipLevel + 1, pos) - y);
		}
		else
			y = hermite(s.data.data(), s.frames, pos);
		if (!(timeScale > 0.f && spNow == SP_OFF))
			pos += reverse ? -ratio : ratio;
		y *= edge;  // (sons2, breaks)
		if (fadeIn < 1.f) {
			y *= fadeIn;
			fadeIn = std::min(1.f, fadeIn + fadeInc);
		}
		y *= env;
		env *= decCoef;
		if (env < 1e-4f) {
			finish();
			return 0.f;
		}
		if (fadingOut) {
			y *= fadeOut;
			fadeOut -= 1.f / ((choked ? 0.003f : 0.002f) * sampleRate);
			if (fadeOut <= 0.f) {
				finish();
				return y;
			}
		}
		float amp = 1.f - (lastVelAmt < 0.f ? 0.f : (lastVelAmt > 1.f ? 1.f : lastVelAmt)) * (1.f - vel);
		return y * amp * gainOf(lastGain < 0.f ? 0.f : (lastGain > 1.f ? 1.f : lastGain));
	}

private:
	/// (lot 0312, percus) One sample of the SP-1200: at each tick of its 26.04 kHz
	/// clock the word under the read head (no interpolation), on 12 bits, held
	/// between ticks; then its output filter (FIX, DYN) or none (RAW).
	float spRead(const SampleData& s, float sampleRate) {
		spTick += kSpRate / sampleRate;
		if (spTick >= 1.f) {
			spTick -= std::floor(spTick);
			int i = static_cast<int>(pos);
			if (spDrops(spNow)) {  // (hiphop) the word stored at 26.04 kHz under the head
				const double word = std::max(1.0, static_cast<double>(s.rate) / kSpRate);
				i = static_cast<int>(std::floor(pos / word + 1e-9) * word);
			}
			i = i < 0 ? 0 : (i > s.frames - 1 ? s.frames - 1 : i);
			float x = s.data[static_cast<size_t>(i)];
			x = x < -1.f ? -1.f : (x > 1.f ? 1.f : x);
			spHeld = std::round(x * 2047.f) / 2047.f;
		}
		if (spNow == SP_RAW || spNow == SP_DRAW)
			return spHeld;
		// The SSM2044: four poles, a little resonance, its level at DC kept.
		if (--spCount <= 0) {
			spCount = 16;
			float fc = spCloses(spNow) ? 250.f * std::exp2(5.46f * spFEnv) : 11000.f;  // DYN: 11 kHz .. 250 Hz
			fc = std::min(fc, 0.42f * sampleRate);
			spG = 1.f - std::exp(-6.2831853f * fc / sampleRate);
		}
		if (spCloses(spNow))
			spFEnv *= spFK;
		constexpr float k = 1.2f;
		float u = spHeld - k * spLad[3];
		spLad[0] += spG * (u - spLad[0]);
		spLad[1] += spG * (spLad[0] - spLad[1]);
		spLad[2] += spG * (spLad[1] - spLad[2]);
		spLad[3] += spG * (spLad[2] - spLad[3]);
		return (1.f + k) * spLad[3];
	}

	float mipRatioAt = 0.f, mipFrac = 0.f;
	int mipLevel = 0;

	/// (lot1512 liste, 17) SYNC STRETCH: where a new grain starts, within +-5 ms of the
	/// time `at`, where it reads most like the grain that sounds (from `other`, read at
	/// the pitch): their sum keeps its level and its phase (no beating at the joins).
	/// 120 lags of 32 points each: once a grain (30 ms), no allocation.
	double grainAligned(const SampleData& s, double at, double other) const {
		const double room = 0.005 * s.rate;
		const double r = reverse ? -ratio : ratio;
		const double stepLag = std::max(1.0, room / 60.0);
		double best = at, bv = -1e30;
		for (double d = -room; d <= room; d += stepLag) {
			const double c = at + d;
			if (c < 0.0 || c > s.frames - 1)
				continue;
			double sum = 0.0;
			for (int j = 0; j < 32; j++) {
				const double k = j * 4.0 * r;
				sum += static_cast<double>(sampleAt(s, c + k)) * sampleAt(s, other + k);
			}
			if (sum > bv) {
				bv = sum;
				best = c;
			}
		}
		return best;
	}
	/// (lot2012 verif) The attack scanner, ahead of the grains up to `upTo`: stops on
	/// the next attack (onsetNext: the first point of it over a fifth of its peak) and
	/// waits there until it is played. 30 ms after an attack it finds none.
	void scanOnsets(const SampleData& s, double from, double upTo) {
		if (onsetNext >= 0.0)
			return;
		if (scanAt < static_cast<int>(from) - static_cast<int>(0.005f * s.rate)) {
			// Left behind (unguarded a while): from the time, never a long catch-up.
			scanAt = static_cast<int>(from);
			scanQuiet = std::max(scanQuiet, scanAt + static_cast<int>(0.02f * s.rate));
		}
		const int end = std::min(static_cast<int>(upTo), static_cast<int>(sliceNow >= 0 ? segB : s.frames));
		const float* x = s.data.data();
		while (scanAt < end) {
			const float e = x[scanAt] * x[scanAt];
			scanF += scanAF * (e - scanF);
			const bool hit = scanAt >= scanQuiet && scanF > 8.f * scanS && scanF > 1e-6f;
			scanS += scanAS * (e - scanS);
			const int det = scanAt++;
			if (!hit)
				continue;
			const int ms = std::max(1, static_cast<int>(0.001f * s.rate));
			float peak = 0.f;
			for (int i = det; i < std::min(s.frames, det + ms); i++)
				peak = std::max(peak, std::fabs(x[i]));
			int on = std::max(0, det - 2 * ms);
			while (on < det && std::fabs(x[on]) < 0.2f * peak)
				on++;
			onsetNext = on;
			scanQuiet = det + 30 * ms;
			return;
		}
	}
	static float sampleAt(const SampleData& s, double p) {
		const int i = static_cast<int>(p);
		return i < 0 || i >= s.frames ? 0.f : s.data[static_cast<size_t>(i)];
	}

	/// 4-point Hermite of `d` (`n` samples) at `p`, its ends held.
	static float hermite(const float* d, int n, double p) {
		int i = static_cast<int>(std::floor(p));
		if (i < 0)
			i = 0;
		if (i > n - 1)
			i = n - 1;
		float t = static_cast<float>(p - i);
		float xm = i > 0 ? d[i - 1] : d[i];
		float x0 = d[i], x1 = i + 1 < n ? d[i + 1] : x0;
		float x2 = i + 2 < n ? d[i + 2] : x1;
		float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
		return ((c3 * t + c2) * t + c1) * t + x0;
	}
	/// The sample at `p` (in samples of the file) read from copy `m` (0: the file).
	static float level(const SampleData& s, int m, double p) {
		if (m <= 0)
			return hermite(s.data.data(), s.frames, p);
		const std::vector<float>& v = s.mip[m - 1];
		return hermite(v.data(), static_cast<int>(v.size()), p / static_cast<double>(1 << m));
	}

	/// The hit is over: the one waiting (a new hit during the fade) starts.
	void finish() {
		if (fadingOut && !choked && next) {
			const SampleData* n = next;
			begin(n, nextVel);
			return;
		}
		stop();
	}
};

}  // namespace foret
