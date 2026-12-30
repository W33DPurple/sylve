#pragma once
// (lot 1212 jointures, ANALYSE_1212 synthèse § 8, genres manque 4) VOICE FX:
// ORAGE's gestures on ONE channel of Core, held at the finger. Pure C++17,
// no Rack header (tests/test_lot1212_jointures_voicefx.cpp).
//
// Volume (Core's channels), Repeat held: the pads play one channel each
// (column = channel of the bank), bottom to top:
//   row 1  CUT        the channel out while held (3 ms ramps)
//   row 2  STUT 1/4   the beat that comes, repeated while held
//   row 3  STUT 1/8
//   row 4  STUT 1/16
//   row 5  STUT 1/32
//   row 6  THROW      the channel thrown full into bus B (the echo) while held;
//                     let go: the send falls in 30 ms, the echoes ring on
//   row 7  DUB        THROW with the dry cut: only its echo is heard
//   row 8  THROW A    (corr console, A9) the channel thrown into bus A (the
//                     reverb) while held, the dry kept; let go: the send falls
//                     in 30 ms, the tail rings on
// One channel at a time (a pad of another column takes over). Let go of the
// pad or of Repeat: the channel comes back as it was. Nothing at rest: Core
// calls process() only for the channel playing (ch).
// The audio thread's only (the pads come on it). The memory of the stutter
// is prepared at construction and on stream setup.
// (corr console, A8, 14/12) STUT: the slice starts on Core's grid when the clock
// runs (process()'s `beats`): on the next division of the slice's length, or at
// once if the last one passed less than 30 ms ago (the loop then keeps the
// grid's phase: what fell before the press is taken from the next division,
// its hit lands on the grid). The loop's seam is crossfaded over 2 ms onto what
// followed the slice's end (recorded 2 ms longer), not dipped through zero
// (-48 dB at each repeat of a held pad before). Clock stopped: at once, as before.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace voicefx {

enum Mode : uint8_t { M_OFF, M_CUT, M_STUT4, M_STUT8, M_STUT16, M_STUT32, M_THROW, M_DUB, M_THROWA, kModes };
constexpr const char* kModeNames[kModes] = {"-", "CUT", "STUT 1/4", "STUT 1/8", "STUT 1/16", "STUT 1/32", "THROW", "DUB", "THROW A"};
/// The mode of a pad row (0 = bottom); (corr console, A9) row 8: THROW A.
inline Mode modeOfRow(int row) { return row >= 0 && row < 8 ? static_cast<Mode>(row + 1) : M_OFF; }
inline bool isStutter(int m) { return m >= M_STUT4 && m <= M_STUT32; }
/// The length of a stutter's slice in beats.
inline float stutterBeats(int m) { return m == M_STUT4 ? 1.f : m == M_STUT8 ? 0.5f : m == M_STUT16 ? 0.25f : 0.125f; }

struct Fx {
	std::vector<float> buf;
	int ch = -1;           // the channel played (-1: none)
	uint8_t mode = M_OFF;
	bool held = false;
	float dry = 1.f, wet = 0.f, send = 0.f;  // gliding
	float sendA = 0.f, taL = 0.f, taR = 0.f;  // (corr console, A9) THROW A: its send (gliding), what goes into bus A this sample
	int len = 0, pos = 0;
	bool looping = false;
	int wait = -1;  // (corr console, A8) samples until the slice starts on the grid (-1: not worked out yet)
	int edge = 0;   // the seam's crossfade, samples (the slice is recorded this much longer)
	bool firstTurn = false;

	Fx() { prepare(48000.f); }

	// Stream setup only. One beat at Core's minimum 20 BPM, plus the seam.
	void prepare(float rate) {
		const size_t frames = static_cast<size_t>(std::ceil(3.002 * std::max(8000.f, rate)));
		if (buf.size() != 2 * frames)
			std::vector<float>(2 * frames).swap(buf);
		len = pos = 0;
		looping = false;
		wet = 0.f;
	}

	/// A pad down: channel `c` in mode `m`.
	void press(int c, int m) {
		if (m <= M_OFF || m >= kModes)
			return;
		ch = c;
		mode = static_cast<uint8_t>(m);
		held = true;
		pos = 0;
		len = 0;
		looping = false;
		wait = -1;
		if (!isStutter(m))
			wet = 0.f;
	}
	/// A pad up (of channel `c`; -1: whatever plays, Repeat let go).
	void release(int c = -1) {
		if (ch >= 0 && (c < 0 || c == ch))
			held = false;
	}
	bool playing() const { return ch >= 0; }

	/// Channel `ch`'s sample after its fader (in place); `tl`, `tr`: what it
	/// throws into the echo bus. `bpm`, `rate`: the clock's; `beats`: Core's
	/// position in beats while its clock runs (< 0: stopped, no grid).
	void process(float& l, float& r, float& tl, float& tr, float bpm, float rate, double beats = -1.0) {
		tl = tr = 0.f;
		const float fast = 1.f - std::exp(-1.f / (0.003f * rate));   // 3 ms
		const float slow = 1.f - std::exp(-1.f / (0.030f * rate));   // 30 ms
		const bool cutDry = held && (mode == M_CUT || mode == M_DUB);
		const float dryWant = cutDry ? 0.f : 1.f;
		dry += (dryWant - dry) * fast;
		const bool throwing = held && (mode == M_THROW || mode == M_DUB);
		send += ((throwing ? 1.f : 0.f) - send) * (throwing ? fast : slow);
		const bool throwA = held && mode == M_THROWA;  // (corr console, A9)
		sendA += ((throwA ? 1.f : 0.f) - sendA) * (throwA ? fast : slow);
		const float inL = l, inR = r;
		// the stutter: the slice that comes recorded, then looped
		float sl = inL, sr = inR;
		if (isStutter(mode)) {
			if (len == 0) {
				float b = bpm > 1.f ? bpm : 120.f;
				edge = static_cast<int>(0.002f * rate);
				edge = edge < 1 ? 1 : edge;
				const int kMaxFrames = static_cast<int>(buf.size() / 2);
				edge = std::min(edge, kMaxFrames / 2);
				len = static_cast<int>(std::lround(stutterBeats(mode) * 60.0 / b * rate));
				len = len < 64 ? 64 : (len > kMaxFrames - edge ? kMaxFrames - edge : len);
				edge = edge * 2 > len ? len / 2 : edge;
				// (corr console, A8) where the slice starts on the grid
				wait = 0;
				if (beats >= 0.0) {
					double d = stutterBeats(mode), ph = std::fmod(beats, d);
					double since = ph * 60.0 / b;  // seconds since the last division
					if (since >= 0.030) {
						wait = static_cast<int>(std::lround((d - ph) * 60.0 / b * rate));
						wait = wait >= len ? 0 : wait;  // (a division a sample away: at once)
					}
				}
			}
			if (wait > 0)
				wait--;  // the next division: the channel as it is until then
			else if (!looping) {
				buf[2u * static_cast<size_t>(pos)] = inL;
				buf[2u * static_cast<size_t>(pos) + 1u] = inR;
				if (++pos >= len) {
					pos = 0;
					looping = true;
					firstTurn = true;
				}
			}
			else {
				// The seam: over its first `edge` samples the loop comes in from
				// what followed the slice's end (recorded on the first turn, as it
				// plays: the channel itself then), no dip.
				size_t p = static_cast<size_t>(pos);
				sl = buf[2u * p];
				sr = buf[2u * p + 1u];
				if (pos < edge) {
					size_t q = static_cast<size_t>(len + pos);
					if (firstTurn) {
						buf[2u * q] = inL;
						buf[2u * q + 1u] = inR;
					}
					float g = (static_cast<float>(pos) + 0.5f) / static_cast<float>(edge);
					sl = buf[2u * q] + g * (sl - buf[2u * q]);
					sr = buf[2u * q + 1u] + g * (sr - buf[2u * q + 1u]);
				}
				if (++pos >= len) {
					pos = 0;
					firstTurn = false;
				}
			}
			wet += ((held && looping ? 1.f : 0.f) - wet) * fast;
		}
		l = (inL + wet * (sl - inL)) * dry;
		r = (inR + wet * (sr - inR)) * dry;
		tl = inL * send;
		tr = inR * send;
		taL = inL * sendA;
		taR = inR * sendA;
		// let go and back to the channel as it was: nothing more to do
		if (!held && dry > 0.9999f && wet < 1e-4f && send < 1e-4f && sendA < 1e-4f) {
			ch = -1;
			mode = M_OFF;
			dry = 1.f;
			wet = send = sendA = 0.f;
		}
	}
};

}  // namespace voicefx
