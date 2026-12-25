#pragma once
// (corr console, A6, 14/12) BAND of an insert's SLOT B: B treats only the highs
// (HI), the lows (LO) or a middle band (MID, 1 or 2 octaves wide) of the sound;
// the rest goes round B untouched (as late as B's own latency) and both are
// summed again. Linkwitz-Riley 24 dB crossovers (two Butterworth biquads each
// side): low + high = an all-pass, flat to the 0.1 dB; the middle band's low part
// goes through the same all-pass at the upper corner (the three bands sum flat).
// ALL (the default, every patch of before): nothing here runs. Pure C++17.
//
// One encoder (encoder 3 with slot B shown, core/Insert.hpp insertTurn) walks
// ALL, HI 100 Hz .. 10 kHz, LO 100 Hz .. 10 kHz, MID 1 octave, MID 2 octaves
// (centres 100 Hz .. 10 kHz), a third of an octave a step.
#include <cmath>
#include <cstdio>

namespace core {
namespace band {

// (corr2 console, A11, U18) SIDE and CENTRE (shown "MID") at the end: B treats the
// side (L - R) / 2 or the centre (L + R) / 2 of the sound, the other goes round B
// untouched (B's out brought back to the side / the centre alone: the other is
// kept to the bit). Saved "band=SIDE" / "band=CENTRE".
enum Mode : uint8_t { B_ALL, B_HI, B_LO, B_MID, B_SIDE, B_CENTRE, kModes };
constexpr int kFreqs = 21;  // 100 Hz .. 10 kHz, a third of an octave a step
constexpr int kWalk = 1 + 4 * kFreqs + 2;  // ALL, HI x21, LO x21, MID 1 oct x21, MID 2 oct x21, SIDE, CENTRE
inline bool stereoMode(int m) { return m == B_SIDE || m == B_CENTRE; }
inline float freqAt(int i) { return 100.f * std::pow(2.f, static_cast<float>(i) / 3.f); }
/// The place on the walk of (mode, hz, oct).
inline int walkOf(int mode, float hz, float oct) {
	if (mode <= B_ALL || mode >= kModes)
		return 0;
	if (stereoMode(mode))  // (corr2 console, A11)
		return 1 + 4 * kFreqs + (mode == B_SIDE ? 0 : 1);
	float x = 3.f * std::log2((hz > 1.f ? hz : 1.f) / 100.f);
	int i = static_cast<int>(std::lround(x));
	i = i < 0 ? 0 : (i >= kFreqs ? kFreqs - 1 : i);
	int block = mode == B_HI ? 0 : (mode == B_LO ? 1 : (oct > 1.5f ? 3 : 2));
	return 1 + block * kFreqs + i;
}
/// (mode, hz, oct) of place `w` on the walk.
inline void fromWalk(int w, int& mode, float& hz, float& oct) {
	w = w < 0 ? 0 : (w >= kWalk ? kWalk - 1 : w);
	if (w == 0) {
		mode = B_ALL;
		return;
	}
	if (w > 4 * kFreqs) {  // (corr2 console, A11)
		mode = w == 1 + 4 * kFreqs ? B_SIDE : B_CENTRE;
		return;
	}
	int block = (w - 1) / kFreqs, i = (w - 1) % kFreqs;
	mode = block == 0 ? B_HI : (block == 1 ? B_LO : B_MID);
	hz = freqAt(i);
	if (mode == B_MID)
		oct = block == 3 ? 2.f : 1.f;
}
/// "ALL", "HI 2.5k", "LO 250Hz", "M1 1.0k" (MID 1 octave), "M2 400Hz".
inline void text(int mode, float hz, float oct, char* out, size_t size) {
	char f[12];
	if (hz >= 1000.f)
		std::snprintf(f, sizeof(f), "%.1fk", static_cast<double>(hz / 1000.f));
	else
		std::snprintf(f, sizeof(f), "%dHz", static_cast<int>(std::lround(hz)));
	switch (mode) {
		case B_HI: std::snprintf(out, size, "HI %s", f); break;
		case B_LO: std::snprintf(out, size, "LO %s", f); break;
		case B_MID: std::snprintf(out, size, "M%d %s", oct > 1.5f ? 2 : 1, f); break;
		case B_SIDE: std::snprintf(out, size, "%s", "SIDE"); break;  // (corr2 console, A11)
		case B_CENTRE: std::snprintf(out, size, "%s", "MID"); break;
		default: std::snprintf(out, size, "%s", "ALL"); break;
	}
}

/// A biquad (transposed direct form II), Butterworth low / high pass.
struct Bq {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;
	void set(bool high, float hz, float sr) {
		float w = 6.2831853f * (hz < 0.45f * sr ? hz : 0.45f * sr) / sr;
		float c = std::cos(w), al = std::sin(w) * 0.70710678f;  // Q = 1/sqrt(2)
		float n = 1.f / (1.f + al);
		if (high) {
			b0 = b2 = (1.f + c) * 0.5f * n;
			b1 = -(1.f + c) * n;
		}
		else {
			b0 = b2 = (1.f - c) * 0.5f * n;
			b1 = (1.f - c) * n;
		}
		a1 = -2.f * c * n;
		a2 = (1.f - al) * n;
	}
	float run(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
	void clear() { z1 = z2 = 0.f; }
};
/// A Linkwitz-Riley 24 dB crossover at one frequency, one channel: low and high.
struct Lr4 {
	Bq lo[2], hi[2];
	void set(float hz, float sr) {
		for (int k = 0; k < 2; k++) {
			lo[k].set(false, hz, sr);
			hi[k].set(true, hz, sr);
		}
	}
	void split(float x, float& l, float& h) {
		l = lo[1].run(lo[0].run(x));
		h = hi[1].run(hi[0].run(x));
	}
	void clear() {
		for (int k = 0; k < 2; k++) {
			lo[k].clear();
			hi[k].clear();
		}
	}
};

/// The split of both channels: `inBand` goes through slot B, `rest` round it.
struct Split {
	Lr4 a[2], b[2], ap[2];  // a: the corner (HI, LO) or the lower one (MID); b: MID's upper; ap: MID's low through b's all-pass
	float sr = 48000.f;
	float hzNow = -1.f, octNow = -1.f;  // the corners as they glide (log), -1: not yet
	int tick = 0;
	int modeNow = B_ALL;
	float fade = 0.f;  // the split's share (0: all through B), 10 ms each way
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		hzNow = -1.f;
	}
	void clear() {
		for (int c = 0; c < 2; c++) {
			a[c].clear();
			b[c].clear();
			ap[c].clear();
		}
	}
	void corners(float hz, float oct) {
		if (modeNow == B_MID) {
			float h = std::pow(2.f, 0.5f * oct);
			float f1 = hz / h, f2 = hz * h;
			for (int c = 0; c < 2; c++) {
				a[c].set(f1, sr);
				b[c].set(f2, sr);
				ap[c].set(f2, sr);
			}
		}
		else
			for (int c = 0; c < 2; c++)
				a[c].set(hz, sr);
	}
	/// Nothing to do: ALL and no fade under way (the caller skips process()).
	bool idle(int mode) const { return mode == B_ALL && modeNow == B_ALL; }
	/// One sample. `mode`, `hz`, `oct` as saved. In: x[2]; out: band[2], rest[2].
	/// A change of mode: the old split goes out over 10 ms (to all through B),
	/// the new one comes in over 10 ms.
	void process(int mode, float hz, float oct, const float* x, float* inBand, float* rest) {
		float step = 1.f / (0.01f * sr);
		if (mode != modeNow) {
			fade -= step;
			if (fade <= 0.f || modeNow == B_ALL) {
				fade = 0.f;
				modeNow = mode;
				clear();
				hzNow = -1.f;
			}
		}
		else if (fade < 1.f && modeNow != B_ALL)
			fade = fade + step > 1.f ? 1.f : fade + step;
		if (modeNow == B_ALL) {
			for (int c = 0; c < 2; c++) {
				inBand[c] = x[c];
				rest[c] = 0.f;
			}
			return;
		}
		// The corners glide (20 ms, in octaves), coefficients every 16 samples.
		if (hzNow < 0.f) {
			hzNow = hz;
			octNow = oct;
			corners(hzNow, octNow);
			tick = 0;
		}
		else if (++tick >= 16) {
			tick = 0;
			if (hzNow != hz || octNow != oct) {
				float k = 16.f / (0.02f * sr);
				k = k > 1.f ? 1.f : k;
				float lg = std::log2(hzNow) + k * (std::log2(hz) - std::log2(hzNow));
				hzNow = std::fabs(lg - std::log2(hz)) < 1e-4f ? hz : std::exp2(lg);
				octNow += k * (oct - octNow);
				if (std::fabs(octNow - oct) < 1e-4f)
					octNow = oct;
				corners(hzNow, octNow);
			}
		}
		if (stereoMode(modeNow)) {  // (corr2 console, A11) no corners: the side or the centre
			const float m = 0.5f * (x[0] + x[1]), s = 0.5f * (x[0] - x[1]);
			const float b0 = modeNow == B_SIDE ? s : m, b1 = modeNow == B_SIDE ? -s : m;
			const float r0 = modeNow == B_SIDE ? m : s, r1 = modeNow == B_SIDE ? m : -s;
			inBand[0] = fade * b0 + (1.f - fade) * x[0];
			inBand[1] = fade * b1 + (1.f - fade) * x[1];
			rest[0] = fade * r0;
			rest[1] = fade * r1;
			return;
		}
		for (int c = 0; c < 2; c++) {
			float lo, hi, bnd, rst;
			a[c].split(x[c], lo, hi);
			if (modeNow == B_HI) {
				bnd = hi;
				rst = lo;
			}
			else if (modeNow == B_LO) {
				bnd = lo;
				rst = hi;
			}
			else {
				float mid, top, l2, h2;
				b[c].split(hi, mid, top);
				ap[c].split(lo, l2, h2);
				bnd = mid;
				rst = l2 + h2 + top;
			}
			// Coming in: from everything through B to the split.
			inBand[c] = fade * bnd + (1.f - fade) * x[c];
			rest[c] = fade * rst;
		}
	}
};

}  // namespace band
}  // namespace core
