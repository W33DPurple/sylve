#pragma once
// A machine frozen: some bars of its sound recorded, then played in its place.
// The machine is not computed any more. Everything but arm() / thaw() / tick
// of the screen runs on the audio thread, inside the machine's own turn
// (BlockCore.inl), so that what it reads of the clock is what the machine did.
#include "AppEngine.hpp"
#include <atomic>
#include <vector>

namespace appeng {

struct Frozen {
	enum State : int { WAIT, RECORD, PLAY, THAW, DONE, FAILED, GONE, COME };
	static constexpr int kFade = 1024;
	static constexpr int kLanes = 10;  // main and its elements' sends A-D, stereo
	std::atomic<int> state{WAIT};
	std::atomic<bool> thawAsk{false};
	/// The machine is about to be taken away or switched off: its sound and its sends go down in 20 ms, then GONE, silent.
	std::atomic<bool> leave{false};
	/// Switched on again, before it is computed: its sound comes up in 20 ms, then DONE.
	void come() { fade_ = 0, back = true, leave = false, state.store(COME, std::memory_order_release); }
	bool back = false;  // UI
	std::atomic<float> progress{0.f};
	std::atomic<float> drift{0.f};  // samples off the clock at the last turn of the loop
	int bars = 4;
	bool free = false;  // the clock stopped: a loop of its own
	double doneAt = 0.0;  // UI

	/// UI thread. Room for `bars` bars at this tempo (or `sec` seconds, free).
	void prepare(int bars, bool free, double ticks, float bpm, float sampleRate, double sec);
	/// True: the machine must not be computed, l and r are its sound.
	bool before(void* tap, int64_t frame, float& l, float& r);
	/// After the machine's own sample: recorded, or faded in.
	void after(void* tap, int64_t frame, float& l, float& r);

private:
	std::vector<float> v_[kLanes];
	bool lane_[5] = {true, false, false, false, false};
	int room_ = 0, len_ = 0, at_ = 0, fade_ = 0;
	int64_t ticks_ = 0, origin_ = 0, lastTick_ = -1;
	double pos_ = 0.0, old_ = 0.0;
	int cross_ = 0;     // samples left of a jump's crossfade
	float gain_ = 1.f;  // 0 while the clock is stopped
	float bpm_ = 120.f;
	bool was_ = false;
	float read(int lane, double p) const;
	void give(void* tap, int64_t frame, float dry, float& l, float& r);
	void close();
	void hush(void* tap, int64_t frame, float g, float& l, float& r);
};
}  // namespace appeng
