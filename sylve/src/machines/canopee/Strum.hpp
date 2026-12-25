#pragma once
// CANOPÉE — STRUM (2026-11-18, lot SONS4, cordes): the notes of a chord one
// after the other, as a hand strums a guitar or rolls a harp. It touches the
// playing of CANOPEE, not its engines: every engine strums.
//
// What CANOPEE's router receives in the same sample (a chord of the pads, of
// the sequence's step, of a link next door) is held a moment and let go a
// voice at a time: TIME between two voices (4 to 64 ms), from the lowest up
// (DOWN, the downstroke), from the highest down (UP), or the one then the
// other, a chord to the next (ALT: the strokes of a strumming hand, the up
// strokes a little softer). A note alone goes at once (no delay added to a
// melody or an arpeggio); a note let go before it sounded never sounds.
//
// One setting of the sound (Sound::strum, "strum" in the patch, absent = off):
// 0 = off, then 1-8 DOWN, 9-16 UP, 17-24 ALT at the eight times. Turned on
// PAS 3/6 ARP, encoder 8, at the Push and on the panel.
#include <cstdint>
#include <cstdio>

namespace canopee {

constexpr int kStrumTimes = 8;
constexpr float kStrumMs[kStrumTimes] = {4.f, 8.f, 12.f, 16.f, 24.f, 32.f, 48.f, 64.f};
enum StrumDir { SD_DOWN, SD_UP, SD_ALT, SD_COUNT };
constexpr const char* kStrumDirNames[SD_COUNT] = {"DN", "UP", "ALT"};
constexpr int kStrumSteps = 1 + SD_COUNT * kStrumTimes;  // 0 = off

inline int strumClamp(int k) { return k < 0 ? 0 : (k >= kStrumSteps ? kStrumSteps - 1 : k); }
inline float strumMs(int k) { return k <= 0 ? 0.f : kStrumMs[(strumClamp(k) - 1) % kStrumTimes]; }
inline int strumDir(int k) { return k <= 0 ? SD_DOWN : (strumClamp(k) - 1) / kStrumTimes; }
/// "OFF", "DN 12", "UP 24", "ALT 8" (ms between two voices).
inline void strumText(int k, char* buf, size_t size) {
	if (k <= 0)
		std::snprintf(buf, size, "OFF");
	else
		std::snprintf(buf, size, "%s %d", kStrumDirNames[strumDir(k)], static_cast<int>(strumMs(k)));
}

/// The notes held back, and when each goes.
struct StrumQueue {
	struct Ev {
		int8_t note;
		uint8_t vel;
		uint8_t mask;   // the layers (a line's), 0 = the router's own choice
		bool fresh;     // came this sample: its place in the chord not given yet
		int32_t wait;   // samples before it goes
		int32_t late;   // (FIX2) HUMAN: samples added before the strum's own wait
		bool mel;       // (lot1512 liste) a note of SON 1's MELODY line (CH+MEL): only its own end cancels it
	};
	static constexpr int kRoom = 32;
	Ev ev[kRoom] = {};
	int n = 0;
	int fresh = 0;
	bool up = false;      // ALT: the next chord goes up
	bool firing = false;  // what is let go goes through, not back in
	int32_t late = 0;     // (FIX2) HUMAN: the next notes this many samples late (strum off too)

	void clear() {
		n = 0;
		fresh = 0;
	}
	/// A note for the router: true = held (strum on), false = let it through.
	bool take(int setting, int note, int velocity, uint8_t mask, bool mel = false) {
		if ((setting <= 0 && late <= 0) || firing || n >= kRoom)
			return false;
		ev[n++] = Ev{static_cast<int8_t>(note), static_cast<uint8_t>(velocity), mask, true, 0, late, mel};
		fresh++;
		return true;
	}
	/// A note let go: true = it was still held back (it never sounds).
	/// (lot1512 liste) `mel`: the melody's end cancels the melody's note only, a chord's
	/// end a chord's (the same note in both: the other one sounds on).
	bool cancel(int note, bool mel = false) {
		for (int i = n - 1; i >= 0; i--)
			if (ev[i].note == note && ev[i].mel == mel) {
				if (ev[i].fresh)
					fresh--;
				for (int k = i; k < n - 1; k++)
					ev[k] = ev[k + 1];
				n--;
				return true;
			}
		return false;
	}
	bool idle() const { return n == 0; }
	/// One sample: the chord that came is put in order, what is due goes to
	/// `fire(note, velocity, mask)`.
	template <typename F>
	void step(int setting, float sampleRate, F&& fire) {
		if (n == 0)
			return;
		if (fresh > 0) {
			int idx[kRoom], m = 0;
			for (int i = 0; i < n; i++)
				if (ev[i].fresh)
					idx[m++] = i;
			// The order: low to high (insertion sort, a chord has few notes).
			for (int a = 1; a < m; a++)
				for (int b = a; b > 0 && ev[idx[b]].note < ev[idx[b - 1]].note; b--) {
					int t = idx[b];
					idx[b] = idx[b - 1];
					idx[b - 1] = t;
				}
			int dir = strumDir(setting);
			bool goUp = dir == SD_UP || (dir == SD_ALT && up);
			if (dir == SD_ALT && m > 1)
				up = !up;
			float per = strumMs(setting) * 0.001f * sampleRate;
			for (int r = 0; r < m; r++) {
				Ev& e = ev[idx[goUp ? m - 1 - r : r]];
				e.wait = e.late + static_cast<int32_t>(static_cast<float>(r) * per);
				e.fresh = false;
				if (goUp && dir == SD_ALT && m > 1) {
					int v = static_cast<int>(static_cast<float>(e.vel) * 0.88f);
					e.vel = static_cast<uint8_t>(v < 1 ? 1 : v);
				}
			}
			fresh = 0;
		}
		firing = true;
		for (int i = 0; i < n;) {
			if (ev[i].wait <= 0) {
				Ev e = ev[i];
				for (int k = i; k < n - 1; k++)
					ev[k] = ev[k + 1];
				n--;
				fire(static_cast<int>(e.note), static_cast<int>(e.vel), e.mask);
			}
			else {
				ev[i].wait--;
				i++;
			}
		}
		firing = false;
	}
};

}  // namespace canopee
