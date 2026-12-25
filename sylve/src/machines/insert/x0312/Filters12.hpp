#pragma once
// (2026-12-03, lot 0312 effets) Two boxes of character, written here:
//   SHERMAN  the Sherman Filterbank 2: two resonant filters, in SERIAL or in
//            PARALLEL, each low, band or high pass (TYPE: the pair), the second
//            SPACE octaves from the first, RESO to the edge of their scream, a
//            hot input (DRIVE) that saturates them, an envelope follower (ENV,
//            up or down) and an LFO on the tempo. Sources: Sherman Filterbank 2
//            manual (two filters, serial / parallel, input gain, resonance to
//            self-oscillation, envelope follower, LFO); the curves, the
//            saturation and the ranges are (est.).
//   BISCUIT  the OTO Machines Biscuit: an 8-bit converter whose BITS are cut
//            one by one (MODE MUTE) or turned upside down (MODE INVERT: its
//            "waveshaper"), the sample rate brought down (RATE), DRIVE into the
//            converter, then its resonant analog filter (CUTOFF, RESO, FILTER
//            low, high, band pass) that ENV opens with the level. Sources: OTO
//            Biscuit manual (8 bit switches, bit inversion in waveshaper mode,
//            downsampling, a 12 dB multimode filter with resonance); the
//            converter's scale and the filter's law are (est.).
// Both keep their level near what comes in (insv2::AutoGain: a scream keeps
// its scream, not the jump of level). Volts in and out; nothing allocated.
#include "Studio12.hpp"

namespace ins12 {

/// A state-variable filter whose integrators saturate (the Sherman's growl
/// when driven). One sample: lp, bp, hp.
struct DirtySvf {
	float s1 = 0.f, s2 = 0.f, g = 0.1f, k = 1.f, lp = 0.f, bp = 0.f, hp = 0.f;
	void reset() { s1 = s2 = lp = bp = hp = 0.f; }
	void set(float hz, float res, float sr) {
		hz = clampf(hz, 16.f, 0.42f * sr);
		g = std::tan(kPi * hz / sr);
		k = 2.f - 1.94f * clampf(res, 0.f, 1.f);  // Q from 0.5 to about 16: rings, never for ever
	}
	void process(float x) {
		// the bandpass state through a soft curve (est.): loud = darker, wider
		float sb = 3.f * std::tanh(s1 / 3.f);
		hp = (x - (k + g) * sb - s2) / (1.f + g * (k + g));
		float v1 = g * hp;
		bp = v1 + sb;
		s1 = bp + v1;
		float v2 = g * bp;
		lp = v2 + s2;
		s2 = lp + v2;
		if (!std::isfinite(s1 + s2))
			reset();
	}
	float out(int type) const { return type == 0 ? lp : (type == 1 ? bp * k : hp); }
};

// --- SHERMAN ----------------------------------------------------------------------------------
constexpr const char* kLabelsShermanType[5] = {"LP LP", "LP HP", "BP BP", "HP HP", "BP LP"};
constexpr int kShermanTypes[5][2] = {{0, 0}, {0, 2}, {1, 1}, {2, 2}, {1, 0}};  // 0 LP, 1 BP, 2 HP
constexpr const char* kLabelsShermanRoute[2] = {"SERIAL", "PARALL"};
constexpr const char* kLabelsShermanLfo[7] = {"OFF", "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS"};
constexpr float kShermanLfoBeats[7] = {0.f, 0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f};
struct Sherman {
	DirtySvf f1[2], f2[2];
	housefx::Follower env;
	insv2::AutoGain ag;
	float sr = 48000.f, oct = 0.f;
	int tick = 0;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		env.set(0.003f, 0.12f, sr);
		ag.setSampleRate(sr);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			f1[c].reset();
			f2[c].reset();
		}
		env.reset();
		ag.reset();
		oct = 0.f;
		tick = 0;
	}
	int latency() const { return 0; }
	/// q: FREQ, SPACE, RESO, DRIVE, ENV, TYPE, ROUTE, LFO.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		float inL = l, inR = mono ? l : r;
		float e = env.process(0.5f * (inL + inR));
		int lf = pos(q[7], 7);
		float lfo = 0.f;
		if (lf > 0) {
			double p = c.beats / kShermanLfoBeats[lf];
			float ph = static_cast<float>(p - std::floor(p));
			lfo = ph < 0.5f ? 4.f * ph - 1.f : 3.f - 4.f * ph;
		}
		// the settings every 8 samples (a tan each, two filters a side)
		if ((tick++ & 7) == 0) {
			float o = 6.f * bipolar(clampf(q[4], 0.f, 1.f)) * std::min(e / 3.f, 1.5f) + 1.f * lfo;
			oct = o;
			float hz1 = expMap(clampf(q[0], 0.f, 1.f), 40.f, 12000.f) * fastd::exp2F(clampf(oct, -6.f, 6.f));
			float hz2 = hz1 * fastd::exp2F(3.f * bipolar(clampf(q[1], 0.f, 1.f)));
			float res = clampf(q[2], 0.f, 1.f);
			for (int k = 0; k < 2; k++) {
				f1[k].set(hz1, res, sr);
				f2[k].set(hz2, res, sr);
			}
		}
		int t = pos(q[5], 5), route = pos(q[6], 2);
		float drive = dbToGain(24.f * clampf(q[3], 0.f, 1.f));
		float in[2] = {inL, inR}, out[2];
		for (int k = 0; k < (mono ? 1 : 2); k++) {
			float x = 4.f * std::tanh(in[k] * drive / 4.f);
			f1[k].process(x);
			float a = f1[k].out(kShermanTypes[t][0]);
			if (route == 0) {
				f2[k].process(a);
				out[k] = f2[k].out(kShermanTypes[t][1]);
			}
			else {
				f2[k].process(x);
				out[k] = 0.7f * (a + f2[k].out(kShermanTypes[t][1]));
			}
		}
		if (mono)
			out[1] = out[0];
		float g = ag.step(inL, inR, out[0], out[1]);
		l = stageCeiling(out[0] * g, 8.f, 10.f);
		r = stageCeiling(out[1] * g, 8.f, 10.f);
	}
};

// --- BISCUIT -------------------------------------------------------------------------------------
constexpr int kBiscuitPatterns = 16;
constexpr const char* kLabelsBiscuitBits[kBiscuitPatterns] = {
    "11111111", "11111110", "11111100", "11111000", "11110000", "11100000", "11110111", "11101110",
    "10111111", "11011011", "10101010", "11001100", "01111111", "00111111", "10011001", "01010101"};
constexpr uint8_t kBiscuitMask[kBiscuitPatterns] = {0xFF, 0xFE, 0xFC, 0xF8, 0xF0, 0xE0, 0xF7, 0xEE,
                                                    0xBF, 0xDB, 0xAA, 0xCC, 0x7F, 0x3F, 0x99, 0x55};
constexpr const char* kLabelsBiscuitMode[2] = {"MUTE", "INVERT"};
constexpr const char* kLabelsBiscuitFilter[3] = {"LP", "HP", "BP"};
struct Biscuit {
	insv2::Svf flt[2];
	housefx::Follower env;
	insv2::AutoGain ag;
	float sr = 48000.f, ph = 0.f, held[2] = {0.f, 0.f}, dc[2] = {0.f, 0.f}, dcK = 0.001f;
	int tick = 0;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		env.set(0.004f, 0.15f, sr);
		ag.setSampleRate(sr);
		dcK = lagCoef(1.f / (kTwoPi * 12.f), sr);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			flt[c].reset();
			held[c] = dc[c] = 0.f;
		}
		env.reset();
		ag.reset();
		ph = 1.f;
		tick = 0;
	}
	int latency() const { return 0; }
	/// The converter: `x` (volts) to 8 bits (offset binary over +/-6 V), the
	/// pattern applied, back to volts.
	static float convert(float x, uint8_t mask, bool invert) {
		float u = clampf(x / 6.f, -1.f, 1.f);
		int code = static_cast<int>(std::lround((u + 1.f) * 127.5f));
		code = code < 0 ? 0 : (code > 255 ? 255 : code);
		float centre = 127.5f;
		if (invert)
			code ^= (~mask) & 0xFF;  // the bits off turned upside down
		else {
			code &= mask;
			centre = 0.f;  // what the cut bits take away on average, given back
			for (int b = 0; b < 8; b++)
				centre += (mask >> b) & 1 ? 0.5f * static_cast<float>(1 << b) : 0.f;
		}
		return 6.f * (static_cast<float>(code) - centre) / 127.5f;
	}
	/// q: BITS, MODE, RATE, DRIVE, CUTOFF, RESO, FILTER, ENV.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float inL = l, inR = mono ? l : r;
		float e = env.process(0.5f * (inL + inR));
		uint8_t mask = kBiscuitMask[pos(q[0], kBiscuitPatterns)];
		bool inv = pos(q[1], 2) == 1;
		float rateHz = expMap(clampf(q[2], 0.f, 1.f), 500.f, sr);
		float drive = dbToGain(18.f * clampf(q[3], 0.f, 1.f));
		ph += rateHz / sr;
		bool take = ph >= 1.f;
		if (take)
			ph -= std::floor(ph);
		float in[2] = {inL, inR}, out[2];
		if ((tick++ & 7) == 0) {
			float oct = 5.f * bipolar(clampf(q[7], 0.f, 1.f)) * std::min(e / 3.f, 1.5f);
			float hz = expMap(clampf(q[4], 0.f, 1.f), 60.f, 16000.f) * fastd::exp2F(clampf(oct, -6.f, 6.f));
			float qv = 0.6f + 9.f * clampf(q[5], 0.f, 1.f) * clampf(q[5], 0.f, 1.f);
			for (auto& f : flt)
				f.set(hz, qv, sr);
		}
		int ft = pos(q[6], 3);
		for (int k = 0; k < (mono ? 1 : 2); k++) {
			if (take)
				held[k] = convert(in[k] * drive, mask, inv) / std::sqrt(drive);
			float y = held[k];
			dc[k] += dcK * (y - dc[k]);
			y -= dc[k];
			flt[k].process(y);
			out[k] = ft == 0 ? flt[k].lp : (ft == 1 ? flt[k].hp : flt[k].bpn);
		}
		if (mono)
			out[1] = out[0];
		float g = ag.step(inL, inR, out[0], out[1]);
		l = stageCeiling(out[0] * g, 8.f, 10.f);
		r = stageCeiling(out[1] * g, 8.f, 10.f);
	}
};

}  // namespace ins12
