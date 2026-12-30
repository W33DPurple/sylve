#pragma once
// BRUME — XPANDER (lot 0312 rares, 2026-12-04): the Oberheim Xpander as a pad
// engine. Six voices (the Xpander's six), each its own: two VCOs (saw,
// triangle, pulse, any together; VCO 2 detuned, synced, frequency-modulating
// VCO 1), the filter of fifteen modes (racine/RareBodies.hpp: the same core
// RACINE's XPANDER family plays), a filter envelope, two LFOs of its own and a
// MATRIX of three slots, source -> destination, amount: the Xpander's matrix
// modulation [WP-X] in small. Each voice's LFOs run free from their own phase
// and its random its own, so that six notes held breathe apart: the pad of
// the Xpander and the Matrix-12.
//
// Sources: LFO 1 (triangle), LFO 2 (a random level, gliding: the Xpander's
// RANDOM shape smoothed), ENV (the filter envelope), VOICE (-1 .. 1, each voice
// its own value: the Xpander's per-voice spread), KEY (the note against C3,
// octaves), LEVEL (the note's level: the layer's envelope and pressure).
// Destinations: CUTOFF (+/- 3 octaves), PW, PITCH 2 (+/- 7 semitones), FM,
// RESO, PAN, LEVEL. The matrix runs every 8 samples (the real one is
// computed by its processor too, about every millisecond).
// TIMBRE moves the cutoff (+/- 1.5 octaves), POSITION the pulse's width.
// (lot 0412 rares2) The matrix in full (racine/XpanderMatrix.hpp): 20 slots,
// five LFOs, five DADSR, four ramps, the lag. The three slots of before are
// slots 1-3 (their natives M1-M3 as they were), LFO 1 and 2 the two LFOs of
// before (their rates the natives LFO 1, LFO 2), ENV 1 the filter envelope
// (Env Atk, Env Dec; sustain 0.4, release = its decay); slots 4-20 and the
// rest are the natives past them (XP_CODE0..: the codes of the matrix, not on
// the pages: SOURCE's last page MATRIX turns them). A patch of before plays
// to the sample (tests/test_lot0412_xpm_golden.cpp). New destinations: PITCH
// (both VCOs, an octave a unit), PITCH 1, VCO2 LVL, the LFOs' speed and
// amount, the envelopes' amount and times, the lag's speed.
// Pure C++17, nothing allocated, no Rack header. Figures (est.) are judgement.
#include "../racine/RareBodies.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace brume {
namespace xpander {

enum XpanderN {
	XP_MODE, XP_WAVE1, XP_WAVE2, XP_DETUNE, XP_PW, XP_SYNC, XP_FM, XP_CUTOFF, XP_RESO, XP_ENVAMT, XP_ENVATK, XP_ENVDEC,
	XP_LFO1, XP_LFO2, XP_M1SRC, XP_M1DST, XP_M1AMT, XP_M2SRC, XP_M2DST, XP_M2AMT, XP_M3SRC, XP_M3DST, XP_M3AMT,
	XP_CODE0,  // (lot 0412 rares2) the codes of the matrix from its slot 4 on (racine::xpm, kCodes - 3 of them)
	XP_COUNT = XP_CODE0 + racine::xpm::kCodes - 3
};
namespace xm = racine::xpm;
/// (lot 0412) The sources and destinations are the matrix's (the six and seven of before first).
enum Src { SR_LFO1 = xm::SR_LFO1, SR_LFO2 = xm::SR_LFO2, SR_ENV = xm::SR_ENV1, SR_VOICE = xm::SR_VOICE, SR_KEY = xm::SR_KEY, SR_LEVEL = xm::SR_LEVEL, SR_COUNT = xm::SR_COUNT };
enum Dst { DS_CUTOFF = xm::DS_CUTOFF, DS_PW = xm::DS_PW, DS_PITCH2 = xm::DS_PITCH2, DS_FM = xm::DS_FM, DS_RESO = xm::DS_RESO, DS_PAN = xm::DS_PAN, DS_LEVEL = xm::DS_LEVEL, DS_COUNT = xm::DS_COUNT };
constexpr const char* kSrcSteps = xm::kSrcSteps;
constexpr const char* kDstSteps = xm::kDstSteps;
/// The native that holds code `c` of the matrix (c >= 3: the slots 1-3 are M1-M3).
constexpr int nativeOfCode(int c) { return XP_CODE0 + c - 3; }
/// BRUME's codes at their start: the matrix's, ENV 1's sustain 0.4 and its release = its decay (as before).
inline void codeDefaults(float* c) {
	xm::defaults(c);
	c[xm::C_ENVB] = xm::envBCode(102, 153, 1);
}
/// The codes of natives `n` (the slots 1-3 encoded from M1-M3, their amounts to the hundredth).
inline void codesOf(const float* n, float* c) {
	for (int k = 3; k < xm::kCodes; k++)
		c[k] = n[nativeOfCode(k)];
	for (int k = 0; k < 3; k++) {
		int s = static_cast<int>(std::lround(n[XP_M1SRC + 3 * k])), d = static_cast<int>(std::lround(n[XP_M1DST + 3 * k]));
		int a = static_cast<int>(std::lround(n[XP_M1AMT + 3 * k] * 100.f)) + 100;
		c[k] = xm::slotCode(s, d, a);
	}
}
/// The patch natives `n` play: M1-M3 first (the order of before), then slots
/// 4-20; LFO 1 and 2 at the rates of the natives LFO 1, LFO 2, which always
/// run (LFO 2 draws from the layer's generator, as before), ENV 1 at Env Atk
/// and Env Dec, always (the filter envelope).
inline void decodeNatives(const float* n, xm::Patch& p) {
	xm::resetPatch(p);
	for (int k = 0; k < 3; k++)
		xm::putSlot(p, static_cast<int>(std::lround(n[XP_M1SRC + 3 * k])), static_cast<int>(std::lround(n[XP_M1DST + 3 * k])), n[XP_M1AMT + 3 * k]);
	const float* c = n + XP_CODE0 - 3;  // code k at c[k] for k >= 3
	xm::decodeSlots(c, p, 3);
	xm::decodeGens(c, p);
	p.lfo[0].rate = n[XP_LFO1];
	p.lfo[1].rate = n[XP_LFO2];
	p.env[0].atk = n[XP_ENVATK];
	p.env[0].dec = n[XP_ENVDEC];
	p.lfoRun = static_cast<uint8_t>(p.lfoRun | 3u);
	p.envRun = static_cast<uint8_t>(p.envRun | 1u);
	if (p.usesLag)
		p.mark(p.lagSrc);
}
constexpr int kVoices = 6;
constexpr int kCtl = 8;  // samples between two runs of the matrix
/// The level against the other pad engines (tests/test_lot0312_rares_brume.cpp).
constexpr float kGain = 0.22f;

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

struct Voice {
	racine::rare::BlepOsc v1, v2;
	racine::XpanderFilter filter;
	racine::rare::Noise noise;
	xm::Voice mx;  // (lot 0412) its LFOs, envelopes, ramps, lag: the matrix
	bool wasOn = false;
	int row = -1;
	float o2Last = 0.f;
	// What the matrix set at its last run.
	float cutHz = 1000.f, pw = 0.5f, ratio2 = 1.f, fm = 0.f, reso = 0.f, pan = 0.f, level = 1.f;
	float ratio1 = 1.f, lvl2 = 1.f;  // (lot 0412) PITCH / PITCH 1, VCO2 LVL
};

struct Layer {
	Voice v[kVoices];
	float sr = 48000.f;
	int ctl = 0;
	uint32_t seed = 0x58504E44u;
	xm::Patch patch;  // (lot 0412) decoded from the natives at each run of the matrix
	void setSampleRate(float rate) {
		sr = rate;
		for (Voice& x : v)
			x.filter.setSampleRate(rate);
	}
	void reset() {
		for (int i = 0; i < kVoices; i++) {
			Voice& x = v[i];
			x.v1.reset(0.f);
			x.v2.reset(0.37f);
			x.filter.reset();
			x.noise.s = 0x9E3779B9u * static_cast<uint32_t>(i + 1);
			x.mx.reset(i);  // the LFOs of the six apart from the start
			x.wasOn = false;
			x.row = -1;
			x.o2Last = 0.f;
		}
		ctl = 0;
	}
	float rnd() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed >> 8) * (1.f / 16777216.f);
	}
	/// The matrix and the controls of voice `i`, every kCtl samples.
	void control(Voice& x, int i, const float* n, float hz, float amp, float timbre, float position, float bpm) {
		const float dtc = static_cast<float>(kCtl) / sr;
		xm::Inputs mi;
		mi.hz = hz;
		mi.level = amp;
		mi.vel = amp;
		mi.bpm = bpm;
		mi.voice = i;
		mi.rateSlot = i;
		mi.on = amp > 0.f && x.wasOn;
		x.mx.run(patch, mi, dtc, [this] { return rnd(); });
		const float* m = x.mx.mod;
		float oct = 9.f * clamp01(n[XP_CUTOFF]) + 5.f * clamp01(n[XP_ENVAMT]) * (x.mx.env[0] * x.mx.envAmp(0)) + 3.f * m[DS_CUTOFF] + 3.f * (timbre - 0.5f);
		x.cutHz = 30.f * std::exp2(oct) * std::sqrt(std::fmax(hz, 20.f) / 130.81f);  // half the keyboard's tracking (est.)
		x.pw = 0.5f - 0.45f * clamp01(n[XP_PW] + 0.9f * m[DS_PW] + 0.6f * (position - 0.5f));
		x.ratio2 = std::exp2((30.f * clamp01(n[XP_DETUNE]) / 100.f + 7.f * m[DS_PITCH2]) / 12.f);
		x.fm = clamp01(n[XP_FM] + m[DS_FM]);
		x.reso = clamp01(n[XP_RESO] + m[DS_RESO]);
		x.pan = m[DS_PAN];
		x.level = std::fmax(0.f, std::fmin(2.f, 1.f + m[DS_LEVEL]));
		// (lot 0412) PITCH both VCOs, PITCH 1 VCO 1: an octave a unit (est.); VCO2 LVL.
		x.ratio1 = 1.f;
		if (m[xm::DS_PITCH] != 0.f || m[xm::DS_PITCH1] != 0.f) {
			x.ratio1 = std::exp2(m[xm::DS_PITCH] + m[xm::DS_PITCH1]);
			if (m[xm::DS_PITCH] != 0.f)
				x.ratio2 *= std::exp2(m[xm::DS_PITCH]);
		}
		x.lvl2 = m[xm::DS_VCO2LVL] != 0.f ? std::fmax(0.f, std::fmin(2.f, 1.f + m[xm::DS_VCO2LVL])) : 1.f;
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		l = r = 0.f;
		// The voices keep their row while it sounds; a new row takes a free one.
		for (int i = 0; i < kVoices; i++)
			if (v[i].row >= 0 && in.v[v[i].row].amp <= 0.f)
				v[i].row = -1;
		for (int row = 0; row < 8; row++) {
			if (in.v[row].amp <= 0.f)
				continue;
			bool held = false;
			for (int i = 0; i < kVoices && !held; i++)
				held = v[i].row == row;
			if (held)
				continue;
			for (int i = 0; i < kVoices; i++)
				if (v[i].row < 0) {
					Voice& x = v[i];
					x.row = row;
					x.wasOn = false;  // its envelope starts again below
					x.v1.t = rnd();   // free-running VCOs: never two alike
					x.v2.t = rnd();
					break;
				}
		}
		const bool run = --ctl <= 0;
		if (run) {
			ctl = kCtl;
			decodeNatives(n, patch);
		}
		const int mode = static_cast<int>(std::lround(n[XP_MODE]));
		const int w1 = static_cast<int>(std::lround(n[XP_WAVE1]));
		const int w2 = static_cast<int>(std::lround(n[XP_WAVE2]));
		const bool sync = n[XP_SYNC] > 0.5f;
		const float bend = std::exp2(in.pitchCents / 1200.f);
		for (int i = 0; i < kVoices; i++) {
			Voice& x = v[i];
			if (x.row < 0)
				continue;
			const auto& vi = in.v[x.row];
			float hz = vi.hz * bend;
			if (vi.on && !x.wasOn) {  // a new note (or the pad again): the envelope from the top
				x.mx.noteOn(patch);
				x.wasOn = true;
				control(x, i, n, hz, vi.amp, in.timbre, in.position, in.bpm);
			}
			if (!vi.on)
				x.wasOn = false;
			if (run)
				control(x, i, n, hz, vi.amp, in.timbre, in.position, in.bpm);
			float inc = hz / sr;
			float inc1 = (x.fm > 0.001f ? inc * std::fmax(0.f, 1.f + 2.f * x.fm * x.o2Last) : inc) * x.ratio1;
			float sa, tr, pu;
			racine::XpanderSource::weights(w1 >= 7 ? 0 : w1, sa, tr, pu);
			float y = x.v1.process(inc1, sa, tr, pu, x.pw);
			float o2;
			if (w2 >= 7)
				o2 = x.noise.next();
			else {
				racine::XpanderSource::weights(w2, sa, tr, pu);
				o2 = x.v2.process(inc * x.ratio2, sa, tr, pu, x.pw, sync && x.v1.wrapped, x.v1.wrapX);
			}
			x.o2Last = o2;
			y = 0.6f * (y + o2 * x.lvl2);
			y = x.filter.process(4.f * y, x.cutHz, x.reso, mode);
			y *= kGain * vi.amp * x.level;
			float pan = std::fmax(-1.f, std::fmin(1.f, spreadPanOf(in, x.row) + 0.7f * x.pan));
			l += y * (1.f - pan);
			r += y * (1.f + pan);
		}
	}
	template <class In>
	static float spreadPanOf(const In& in, int row) { return in.rowSpread * ((row & 1) ? 0.6f : -0.6f); }
};


// --- (lot 0412 rares2) the MATRIX page and GEN / MUTATE on the natives ------------------------
/// Field `f` of item `it` turned `delta` detents on natives `n`; the index of
/// the native it wrote. Slots 1-3, the rates of LFO 1-2 and ENV 1's attack and
/// decay are the natives of before (continuous), the rest the codes.
inline int turnNative(float* n, int f, int it, int delta, bool fine) {
	if (!delta)
		return -1;
	const float dir = delta > 0 ? 1.f : -1.f;
	auto nudge = [&](int i, float step, float lo, float hi) {
		float v = n[i] + static_cast<float>(delta) * step * (fine ? 0.25f : 1.f);
		n[i] = v < lo ? lo : (v > hi ? hi : v);
		return i;
	};
	if ((f == xm::F_SRC || f == xm::F_DST || f == xm::F_AMT) && it < 3) {
		if (f == xm::F_AMT)
			return nudge(XP_M1AMT + 3 * it, 0.02f, -1.f, 1.f);
		const bool src = f == xm::F_SRC;
		const int* order = src ? xm::kSrcOrder : xm::kDstOrder;
		const int count = src ? static_cast<int>(xm::SR_COUNT) : static_cast<int>(xm::DS_COUNT);
		const int i = (src ? XP_M1SRC : XP_M1DST) + 3 * it;
		int cur = static_cast<int>(std::lround(n[i])), pos = 0;
		for (int k = 0; k < count; k++)
			if (order[k] == cur)
				pos = k;
		pos += dir > 0.f ? 1 : -1;
		pos = pos < 0 ? 0 : (pos >= count ? count - 1 : pos);
		n[i] = static_cast<float>(order[pos]);
		return i;
	}
	if (f == xm::F_RATE && it < 2 && xm::getField(n + XP_CODE0 - 3, xm::F_SYNC, it) < xm::SY_TEMPO)
		return nudge(XP_LFO1 + it, 1.f / 64.f, 0.f, 1.f);
	if ((f == xm::F_ATK || f == xm::F_DEC) && it == 0)
		return nudge(f == xm::F_ATK ? XP_ENVATK : XP_ENVDEC, 1.f / 64.f, 0.f, 1.f);
	float c[xm::kCodes];
	codesOf(n, c);
	if (f == xm::F_RATE && it < 2)  // TEMPO: the division from the native's rate
		xm::setField(c, f, it, static_cast<int>(n[XP_LFO1 + it] * 255.f + 0.5f));
	xm::turnField(c, f, it, delta, fine);
	if (f == xm::F_RATE && it < 2) {
		n[XP_LFO1 + it] = xm::byte01(xm::getField(c, f, it));
		return XP_LFO1 + it;
	}
	const int code = xm::codeOf(f, it);
	if (code < 3)
		return -1;
	n[nativeOfCode(code)] = c[code];
	return nativeOfCode(code);
}
/// Field `f` of item `it` in words, as natives `n` play it.
inline void fieldTextNative(const float* n, int f, int it, char* out, int size) {
	float c[xm::kCodes];
	codesOf(n, c);
	if (f == xm::F_AMT && it < 3) {
		std::snprintf(out, static_cast<size_t>(size), "%+d", static_cast<int>(std::lround(100.f * n[XP_M1AMT + 3 * it])));
		return;
	}
	if (f == xm::F_RATE && it < 2)
		xm::setField(c, f, it, static_cast<int>(n[XP_LFO1 + it] * 255.f + 0.5f));
	if ((f == xm::F_ATK || f == xm::F_DEC) && it == 0) {
		float sec = f == xm::F_ATK ? xm::envAtkSec(n[XP_ENVATK]) : xm::envDecSec(n[XP_ENVDEC]);
		std::snprintf(out, static_cast<size_t>(size), sec < 1.f ? "%.0f ms" : "%.2f s", sec < 1.f ? 1000.f * sec : sec);
		return;
	}
	if (f == xm::F_RATE && it < 2 && xm::getField(c, xm::F_SYNC, it) < xm::SY_TEMPO) {
		// (lot 0812F, insertb) FAST: the rate as it plays (x20)
		xm::rateText(xm::lfoHz(n[XP_LFO1 + it]) * (xm::getField(c, xm::F_FAST, it) ? xm::kFastHz : 1.f), out, size);
		return;
	}
	xm::fieldText(c, f, it, out, size);
}
/// The integer of field `f` of item `it`, as natives `n` play it.
inline int getFieldNative(const float* n, int f, int it) {
	if (f == xm::F_AMT && it < 3)
		return static_cast<int>(std::lround(100.f * n[XP_M1AMT + 3 * it])) + 100;
	if (f == xm::F_RATE && it < 2)
		return static_cast<int>(n[XP_LFO1 + it] * 255.f + 0.5f);
	if ((f == xm::F_ATK || f == xm::F_DEC) && it == 0)
		return static_cast<int>(n[f == xm::F_ATK ? XP_ENVATK : XP_ENVDEC] * 255.f + 0.5f);
	float c[xm::kCodes];
	codesOf(n, c);
	return xm::getField(c, f, it);
}
/// Field `f` of item `it` to `v`: the native written, -1 = none.
inline int setFieldNative(float* n, int f, int it, int v) {
	const auto put = [n](int i, float x) {
		n[i] = x;
		return i;
	};
	v = v < 0 ? 0 : (v > xm::fieldMax(f) ? xm::fieldMax(f) : v);
	if (it < 3 && f == xm::F_AMT)
		return put(XP_M1AMT + 3 * it, 0.01f * static_cast<float>(v - 100));
	if (it < 3 && (f == xm::F_SRC || f == xm::F_DST))
		return put((f == xm::F_SRC ? XP_M1SRC : XP_M1DST) + 3 * it, static_cast<float>(v));
	if (it < 2 && f == xm::F_RATE)
		return put(XP_LFO1 + it, xm::byte01(v));
	if (it == 0 && (f == xm::F_ATK || f == xm::F_DEC))
		return put(f == xm::F_ATK ? XP_ENVATK : XP_ENVDEC, xm::byte01(v));
	float c[xm::kCodes];
	codesOf(n, c);
	xm::setField(c, f, it, v);
	const int code = xm::codeOf(f, it);
	return code < 3 ? -1 : put(nativeOfCode(code), c[code]);
}
/// How many of the 20 slots sound.
inline int slotsUsedNative(const float* n) {
	int k = 0;
	for (int i = 0; i < 3; i++)
		k += n[XP_M1AMT + 3 * i] != 0.f;
	return k + xm::slotsUsed(n + XP_CODE0 - 3, 3);
}
/// GEN: a matrix of the pads drawn into slots 4-20 and LFOs 3-5, ENVs 2-5
/// (slots 1-3, LFO 1-2, ENV 1: the sound's start, as it was drawn).
inline void genMatrix(float* n, uint32_t seed, float depth) {
	float c[xm::kCodes];
	codesOf(n, c);
	const float env1 = c[xm::C_ENVB], lfo1 = c[xm::C_LFO], lfo2 = c[xm::C_LFO + 1];
	xm::gen(c, seed, xm::CH_PAD, depth, 3, 2);
	c[xm::C_ENVB] = env1;
	c[xm::C_LFO] = lfo1;
	c[xm::C_LFO + 1] = lfo2;
	for (int k = 3; k < xm::kCodes; k++)
		n[nativeOfCode(k)] = c[k];
}
/// MUTATE: the matrix nudged (racine::xpm::mutate) from the anchor's.
inline void mutateMatrix(float* n, const float* anchor, uint32_t seed, float amount) {
	float c[xm::kCodes];
	codesOf(anchor, c);
	xm::mutate(c, seed, amount, xm::CH_PAD, 3, 2);
	for (int k = 3; k < xm::kCodes; k++)
		n[nativeOfCode(k)] = c[k];
}

}  // namespace xpander
}  // namespace brume
