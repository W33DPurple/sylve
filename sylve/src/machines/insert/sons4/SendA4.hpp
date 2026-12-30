#pragma once
// (2026-11-18, lot SONS4, agent effets) Two engines more for Core's send A
// (core/SharedFx.hpp, the bus of the 224), both on its second 224 instance
// (the recipes' `rp`, as ROOM, WASH, SHIMMER and FREEZE are):
//   GATED    the 80s gated reverb (the synth-pop snare): a dense 224 (ROOM,
//            PLATE, HALL), its output opened by what comes in (over THRESH,
//            the louder side), held HOLD (0 .. 600 ms), then shut over RELEASE
//            (0 .. 300 ms): exponentially, or in a straight line for NONLIN
//            (the AMS RMX16's program: the tail cut flat).
//   REVERSE  the reverb read backwards: the 224's tail written in a window of
//            LENGTH (1/8 .. 1 BAR of Core's tempo) and played back reversed in
//            the next one, so that each hit swells up into the beat after it
//            (a window late: what the effect is). FADE shapes the swell's
//            start; DECAY the 224's time; TONE its treble.
// The same object holds the gate's and the windows' state; the ten lines of
// SharedFx.hpp that call it are listed in RAPPORT_SONS4.md (merge). A change
// of engine leaves their 224 ringing on as the others' tail (GATED's ungated;
// REVERSE's still read backwards, window after window, as it fades). The
// window buffer (2 x 2.1 s, up to 96 kHz) is made with the reverb (never on the audio
// thread). Free of <rack.hpp>.
#include "Kit4.hpp"
#include "../../orage/lexicon224/Reverb224.hpp"

#include <vector>

namespace sons4 {

constexpr int kGatedTypes = 4;
constexpr const char* kLabelsGatedType[kGatedTypes] = {"ROOM", "PLATE", "HALL", "NONLIN"};
constexpr int kRevLengths = 4;
constexpr const char* kLabelsRevLength4[kRevLengths] = {"1/8", "1/4", "1/2", "1 BAR"};
constexpr float kRevBeats4[kRevLengths] = {0.5f, 1.f, 2.f, 4.f};
// The knobs (encoders 2-8 of Core's REVERB page) of each, in order.
enum GatedKnob { GK4_SIZE, GK4_HOLD, GK4_RELEASE, GK4_THRESH, GK4_TONE, GK4_PREDLY, GK4_TYPE };
enum RevKnob { RK4_LENGTH, RK4_DECAY, RK4_FADE, RK4_TONE, RK4_PREDLY };

struct SendA4 {
	float sr = 48000.f;
	float bpm = 120.f;  // Core's tempo (SharedFx's owner sets it)
	// GATED
	float det = 0.f, gate = 0.f, held = 0.f;
	bool open = false;
	// REVERSE
	static constexpr float kMaxWindow = 2.1f;  // 1 BAR down to 115 BPM (slower: 2.1 s)
	std::vector<float> buf[2];
	int size = 0, half = 0, wpos = 0, len = 0, k = 0;
	int bank = 0;  // which half is written (the other one plays)
	int playLen = 0;

	SendA4() { prepare(48000.f); }
	void prepare(float rate) {
		const int n = static_cast<int>(2.f * kMaxWindow * rate) + 16;
		if (size == n) return;
		size = n;
		for (auto& b : buf)
			std::vector<float>(static_cast<size_t>(size)).swap(b);
		setSampleRate(rate);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		half = std::min(static_cast<int>(kMaxWindow * sr), size / 2 - 1);
		reset();
	}
	void reset() {
		resetGate();
		resetWindows();
	}
	void resetGate() {
		det = gate = held = 0.f;
		open = false;
	}
	/// REVERSE's windows (a change to GATED leaves them: REVERSE's tail plays on).
	void resetWindows() {
		for (auto& b : buf)
			std::fill(b.begin(), b.end(), 0.f);
		wpos = k = 0;
		len = playLen = 0;
		bank = 0;
	}
	// --- GATED ----------------------------------------------------------------------------
	/// The recipe's 224 for GATED (`type`: the TYPE that sounds, the caller's).
	void gated224(lex224::Params& rp, const float* kn, int type) const {
		rp.net.program = type == 1 ? lex224::VOCAL_PLATE : (type == 2 ? lex224::SMALL_HALL_A : lex224::ROOM_A);
		float t = expMap(kn[GK4_SIZE], 1.f, 5.f);
		rp.net.midTime = rp.net.bassTime = t;
		rp.net.trebleHz = expMap(kn[GK4_TONE], 2000.f, 10000.f);
		rp.net.predelayMs = static_cast<int>(std::lround(100.f * clamp01(kn[GK4_PREDLY])));
		rp.net.diffusion = 63;
		rp.net.modeEnhancement = false;
	}
	/// The gate on what the 224 gave, keyed by what goes in.
	void gatedApply(const float* kn, int type, float inL, float inR, float& yl, float& yr) {
		float a = std::max(std::fabs(inL), std::fabs(inR));
		det = a > det ? a : det * 0.9995f;
		float thr = 5.f * dbToGain(-50.f + 40.f * clamp01(kn[GK4_THRESH]));
		bool nonlin = type == 3;
		if (det > thr) {
			if (!open)
				gate = std::max(gate, 0.f);
			open = true;
			held = 0.6f * clamp01(kn[GK4_HOLD]) * sr + 1.f;
		}
		else if (held > 0.f)
			held -= 1.f;
		else
			open = false;
		float rel = std::max(0.3f * clamp01(kn[GK4_RELEASE]), 0.002f) * sr;
		if (open)
			gate = std::min(1.f, gate + 1.f / (0.004f * sr));  // 4 ms to open
		else if (nonlin)
			gate = std::max(0.f, gate - 1.f / rel);
		else
			gate *= std::exp(-4.6f / rel);  // -40 dB over RELEASE
		if (gate < 1e-5f)
			gate = 0.f;
		yl *= gate;
		yr *= gate;
	}
	float gatedTail(const float* kn) const { return 0.6f * clamp01(kn[GK4_HOLD]) + 0.3f * clamp01(kn[GK4_RELEASE]) + 0.5f; }
	// --- REVERSE --------------------------------------------------------------------------
	void reverse224(lex224::Params& rp, const float* kn) const {
		rp.net.program = lex224::SMALL_HALL_A;
		rp.net.midTime = rp.net.bassTime = expMap(kn[RK4_DECAY], 1.f, 8.f);
		rp.net.trebleHz = expMap(kn[RK4_TONE], 2000.f, 10000.f);
		rp.net.predelayMs = static_cast<int>(std::lround(100.f * clamp01(kn[RK4_PREDLY])));
		rp.net.diffusion = 63;
		rp.net.modeEnhancement = false;
	}
	/// The 224's (yl, yr) into the window written; what comes out: the last window backwards.
	void reverseApply(const float* kn, float& yl, float& yr) {
		if (len <= 0) {
			float b = bpm > 1.f ? bpm : 120.f;
			len = static_cast<int>(kRevBeats4[pos(kn[RK4_LENGTH], kRevLengths)] * 60.f / b * sr);
			len = std::max(64, std::min(len, half - 1));
		}
		int wbase = bank ? half : 0, rbase = bank ? 0 : half;
		buf[0][static_cast<size_t>(wbase + wpos)] = yl;
		buf[1][static_cast<size_t>(wbase + wpos)] = yr;
		float ol = 0.f, orr = 0.f;
		if (playLen > 0 && wpos < playLen) {
			int ri = rbase + playLen - 1 - wpos;
			float x = static_cast<float>(wpos) / static_cast<float>(playLen);
			// The swell: FADE 0 = as the tail is, 1 = from silence, steeper.
			float f = clamp01(kn[RK4_FADE]);
			float env = std::pow(x, 0.5f + 2.f * f);
			float edge = std::min(1.f, static_cast<float>(playLen - wpos) / (0.004f * sr));  // 4 ms out at the end
			ol = buf[0][static_cast<size_t>(ri)] * env * edge;
			orr = buf[1][static_cast<size_t>(ri)] * env * edge;
		}
		if (++wpos >= len) {
			playLen = len;
			wpos = 0;
			bank ^= 1;
			len = 0;  // the next window's length at Core's tempo then
		}
		yl = ol;
		yr = orr;
	}
	float reverseTail(const float* kn) const {
		float b = bpm > 1.f ? bpm : 120.f;
		return 2.f * kRevBeats4[pos(kn[RK4_LENGTH], kRevLengths)] * 60.f / b + 9.f;
	}
};

}  // namespace sons4
