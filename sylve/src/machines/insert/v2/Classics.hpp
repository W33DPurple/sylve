#pragma once
// (2026-11-23, lot v2 moteurs) Three classic boxes, written here (none of the
// replicas of the plugin is one of them):
//   ECHOREC  the Binson Echorec: a magnetic drum read by four heads equally
//            spaced (head n at n times the spacing), the selector of the box
//            (one head, pairs, three, all), SWELL (the feedback that blooms),
//            the valves' warmth in the loop, the drum's wow. SYNC spaces the
//            heads on Core's tempo (1/16: heads at 1/16, 1/8, 3/16, 1/4; 3/16:
//            the dotted psy echoes).
//   BODE     the Moog / Bode frequency shifter: SHIFT on a range of its own
//            (SLOW: a barber-pole phaser; FINE; WIDE: metal), SIDE from the
//            lower sideband to the upper (the middle = both = ring modulation),
//            FEEDBACK through a DELAY (the spiralling echoes of the 1630).
//   MURF     the Moogerfooger MuRF: eight band-passes (200 Hz .. 3.3 kHz)
//            whose levels follow a pattern on Core's tempo (twelve patterns:
//            sweeps, arpeggios, the psy 3/16, a random one), ENV from steps to
//            smooth swells, RES, SHIFT the eight together, SPREAD the right side
//            a few steps later.
// Volts in and out; nothing allocated in process() (the lines by setSampleRate()).
#include "Common.hpp"

namespace insv2 {

// --- ECHOREC -----------------------------------------------------------------------------
constexpr int kEchorecHeads = 12;
constexpr const char* kLabelsEchorecHeads[kEchorecHeads] = {"1", "2", "3", "4", "1+2", "2+3", "3+4", "1+3", "2+4", "1+2+3", "2+3+4", "ALL"};
constexpr uint8_t kEchorecMask[kEchorecHeads] = {1, 2, 4, 8, 3, 6, 12, 5, 10, 7, 14, 15};
constexpr const char* kLabelsEchorecSync[] = {"FREE", "1/16", "1/8", "3/16", "1/4"};
constexpr float kEchorecSyncBeats[5] = {0.f, 0.25f, 0.5f, 0.75f, 1.f};  // between two heads, in beats

struct Echorec {
	static constexpr float kMaxSpacing = 0.5f;  // seconds between two heads (the 4th at 2 s)
	Line line[2];
	housefx::OnePole tone[2], hp[2];
	float sr = 48000.f, spacing = -1.f, wowPh = 0.f, atTone = -1.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		for (auto& x : line)
			x.alloc(static_cast<int>(4.f * kMaxSpacing * 1.02f * sr) + 16);
		hp[0].set(60.f, sr);
		hp[1].set(60.f, sr);
		atTone = -1.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			line[c].clear();
			tone[c].reset();
			hp[c].reset();
		}
		spacing = -1.f;
		wowPh = 0.f;
	}
	int latency() const { return 0; }
	/// q: TIME, HEADS, SWELL, TONE, WOW, AMOUNT, SYNC.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		int sy = pos(q[6], 5);
		float want = sy > 0 ? kEchorecSyncBeats[sy] * 60.f / std::max(c.bpm, 20.f) : expMap(q[0], 0.04f, 0.35f);
		want = clampf(want, 0.01f, kMaxSpacing) * sr;
		// The drum's speed changes as a motor does: a glide (the echoes bend).
		spacing = spacing < 0.f ? want : spacing + (want - spacing) * (6.f / sr);
		if (q[3] != atTone) {
			atTone = q[3];
			float hz = expMap(q[3], 1500.f, 9000.f);
			tone[0].set(hz, sr);
			tone[1].set(hz, sr);
		}
		wowPh += 0.7f / sr;
		if (wowPh >= 1.f)
			wowPh -= 1.f;
		float wow = 1.f + 0.004f * clampf(q[4], 0.f, 1.f) * std::sin(kTwoPi * wowPh);
		uint8_t mask = kEchorecMask[pos(q[1], kEchorecHeads)];
		int n = (mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1) + ((mask >> 3) & 1);
		float norm = 1.f / std::sqrt(static_cast<float>(n));
		// (the heads add up at worst in phase: the loop stays under 1, the swell dies away)
		float swell = 0.9f * clampf(q[2], 0.f, 1.f) / static_cast<float>(n);
		float amount = clampf(q[5], 0.f, 1.f);
		for (int ch = 0; ch < (mono ? 1 : 2); ch++) {
			float sum = 0.f;
			for (int h = 0; h < 4; h++)
				if (mask & (1 << h))
					sum += line[ch].tap(spacing * static_cast<float>(h + 1) * (ch ? 2.f - wow : wow));
			float wet = tone[ch].lp(sum);
			// The valves in the loop: the swell blooms, never runs away.
			float fb = sat(hp[ch].hp(wet) * swell, 4.f);
			float x = ch ? r : l;
			line[ch].push(sat(x + fb, 7.f));
			(ch ? r : l) = x + amount * norm * wet;
		}
		if (mono)
			r = l;
	}
};

// --- BODE --------------------------------------------------------------------------------
constexpr const char* kLabelsBodeRange[] = {"SLOW", "FINE", "WIDE"};
struct Bode {
	housefx::Hilbert hb[2];
	Line fbLine[2];
	float ph = 0.f, sr = 48000.f, fbz[2] = {};
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		for (auto& x : fbLine)
			x.alloc(static_cast<int>(0.5f * sr) + 8);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			hb[c].reset();
			fbLine[c].clear();
			fbz[c] = 0.f;
		}
		ph = 0.f;
	}
	int latency() const { return 0; }
	/// q: SHIFT, RANGE, SIDE, FEEDBACK, DELAY.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		static const float kRange[3] = {3.f, 60.f, 1500.f};
		float b = bipolar(q[0]);
		float hz = kRange[pos(q[1], 3)] * b * std::fabs(b);  // fine around zero
		ph += hz / sr;
		ph -= std::floor(ph);
		float cs = std::cos(kTwoPi * ph), sn = std::sin(kTwoPi * ph);
		float side = clampf(q[2], 0.f, 1.f);  // 0 = down, 0.5 = both, 1 = up
		float up = std::min(1.f, 2.f * side), down = std::min(1.f, 2.f * (1.f - side));
		float fb = 0.8f * clampf(q[3], 0.f, 1.f);
		float dly = std::max(1.f, 0.5f * clampf(q[4], 0.f, 1.f) * sr);
		for (int ch = 0; ch < (mono ? 1 : 2); ch++) {
			float x = (ch ? r : l) + fb * fbz[ch];
			float re, im;
			hb[ch].process(x, re, im);
			float yUp = re * cs - im * sn, yDown = re * cs + im * sn;
			float y = up * yUp + down * yDown;
			y = sat(y, 8.f);
			fbLine[ch].push(y);
			fbz[ch] = fbLine[ch].tap(dly);
			(ch ? r : l) = y;
		}
		if (mono)
			r = l;
	}
};

// --- MURF --------------------------------------------------------------------------------
constexpr int kMurfPatterns = 12;
constexpr const char* kLabelsMurfPattern[kMurfPatterns] = {"UP", "DOWN", "UP-DOWN", "ODD-EVEN", "OUTSIDE", "ARP 3RD",
                                                           "PSY 3/16", "PULSE", "SPIRAL", "PAIRS", "CHORD", "RANDOM"};
constexpr const char* kLabelsMurfRate[] = {"1/32", "1/16", "1/8", "1/4"};
constexpr double kMurfBeats[4] = {0.125, 0.25, 0.5, 1.0};
/// Step `s` (0..15) of pattern `p`: the bands lit (bit b = band b), RANDOM aside.
inline uint8_t murfStep(int p, int s) {
	s &= 15;
	switch (p) {
		case 0: return static_cast<uint8_t>(1u << (s & 7));
		case 1: return static_cast<uint8_t>(0x80u >> (s & 7));
		case 2: { int k = s < 8 ? s : 15 - s; return static_cast<uint8_t>(1u << (k & 7)); }
		case 3: return s & 1 ? 0xAA : 0x55;
		case 4: { static const uint8_t m[4] = {0x81, 0x42, 0x24, 0x18}; int k = s & 7; return m[k < 4 ? k : 7 - k]; }
		case 5: { static const uint8_t m[4] = {0x01, 0x04, 0x10, 0x40}; return m[s & 3]; }
		case 6: return (s % 3 == 0) ? 0x0F : static_cast<uint8_t>(0x10u << (s & 3));  // the 3/16 accent in the lows
		case 7: return s & 1 ? 0x00 : 0xFF;
		case 8: { static const int o[8] = {0, 7, 1, 6, 2, 5, 3, 4}; return static_cast<uint8_t>(1u << o[s & 7]); }
		case 9: { static const uint8_t m[4] = {0x03, 0x0C, 0x30, 0xC0}; return m[s & 3]; }
		case 10: { static const uint8_t m[4] = {0x15, 0x2A, 0x49, 0x92}; return m[(s >> 1) & 3]; }
		default: return 0xFF;
	}
}
struct Murf {
	static constexpr int kBands = 8;
	Svf f[2][kBands];
	float lev[2][kBands] = {};
	GridEdge grid;
	housefx::Noise rng;
	int step = -1;
	uint8_t randMask = 0x11;
	float sr = 48000.f, atRes = -1.f, atShift = -1.f, atQ2 = 5.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		atRes = -1.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++)
			for (int b = 0; b < kBands; b++) {
				f[c][b].reset();
				lev[c][b] = 0.f;
			}
		grid.reset();
		step = -1;
	}
	int latency() const { return 0; }
	/// q: PATTERN, RATE, ENV, RES, SHIFT, SPREAD.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		static const float kHz[kBands] = {200.f, 300.f, 450.f, 675.f, 1000.f, 1500.f, 2200.f, 3300.f};
		if (q[3] != atRes || q[4] != atShift) {
			atRes = q[3];
			atShift = q[4];
			float qq = 2.f + 16.f * clampf(q[3], 0.f, 1.f), mul = std::exp2(bipolar(q[4]));
			atQ2 = 0.5f * qq;
			for (int ch = 0; ch < 2; ch++)
				for (int b = 0; b < kBands; b++)
					f[ch][b].set(kHz[b] * mul, qq, sr);
		}
		double cell = kMurfBeats[pos(q[1], 4)];
		if (grid.step(c.beats, cell)) {
			step = static_cast<int>(std::fmod(std::floor(c.beats / cell), 16.0));
			if (step < 0)
				step += 16;
			randMask = static_cast<uint8_t>(rng.next() * 127.f + 128.f) | static_cast<uint8_t>(1u << (step & 7));
		}
		int pat = pos(q[0], kMurfPatterns);
		float makeup = 3.8f * std::sqrt(atQ2);
		int off = static_cast<int>(std::lround(4.f * clampf(q[5], 0.f, 1.f)));
		// ENV: 2 ms steps .. 200 ms swells.
		float tau = 0.002f + 0.2f * clampf(q[2], 0.f, 1.f) * clampf(q[2], 0.f, 1.f);
		float k = 1.f - std::exp(-1.f / (tau * sr));
		for (int ch = 0; ch < (mono ? 1 : 2); ch++) {
			int s = step < 0 ? 0 : step - (ch ? off : 0);
			uint8_t m = pat == kMurfPatterns - 1 ? randMask : murfStep(pat, s < 0 ? s + 16 : s);
			float x = ch ? r : l, y = 0.f, lit = 0.f;
			for (int b = 0; b < kBands; b++) {
				float want = (m >> b) & 1 ? 1.f : 0.f;
				lev[ch][b] += k * (want - lev[ch][b]);
				f[ch][b].process(x);
				y += lev[ch][b] * f[ch][b].bpn;
				lit += lev[ch][b];
			}
			// A narrow band takes a small share of a full sound: made up by its Q.
			(ch ? r : l) = makeup * y / std::sqrt(std::max(1.f, lit));
		}
		if (mono)
			r = l;
	}
};

}  // namespace insv2
