#pragma once
// A sound file listened to before it goes anywhere: the card plays it over the music, no machine and no recording has it.
#include "../../src/core/SpscQueue.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace appeng {

struct Audition {
	static Audition& get();
	~Audition() { close(); }

	/// UI thread: the file is read by a thread of its own, then heard at an average level; the one before fades out.
	void play(const std::string& path);
	void stop() { play(""); }
	void close();
	/// UI thread: how far it is, 0..1; -1 = nothing plays.
	float at() const { return at_.load(std::memory_order_relaxed); }
	/// The last one read: "kick_01  0.42 s  gain -3.1 dB", or why it could not be (tests).
	std::string said();
	std::atomic<bool> cue{false};  // heard in the headphones of the card alone
	std::atomic<int> played{0};    // how many the card started (tests)

	/// Audio thread: added to these two, in volts.
	void mix(float* l, float* r, int n, float rate);

private:
	struct Clip {
		std::vector<float> l, r;
		float rate = 48000.f, gain = 1.f;
		double at = 0.0;
		int frames() const { return int(l.size()); }
	};
	void run();
	Clip* read(const std::string& path);
	void sweep();
	bool add(Clip& c, float* l, float* r, int n, float rate, float* fade);

	std::atomic<Clip*> next_{nullptr};
	Clip *now_ = nullptr, *gone_ = nullptr;  // the audio thread's
	float fade_ = 1.f;
	SpscQueue<Clip*, 64> trash_;
	std::atomic<int> owed_{0};  // handed over, not freed yet
	std::atomic<float> at_{-1.f};

	std::thread thread_;
	std::mutex m_;
	std::condition_variable wake_;
	std::string want_, said_;
	bool asked_ = false, quit_ = false;
};

}  // namespace appeng
