#pragma once
// The last minutes, always kept in memory: what was good is saved afterwards,
// REC pressed or not. The master, and each machine when asked.
#include "AppEngine.hpp"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace appeng {

struct Rewind : Listener {
	struct Source { int64_t id; std::string name; };
	~Rewind() override { if (saver_.joinable()) saver_.join(); }

	/// UI thread, at each frame: what is kept (the first = the master).
	void watch(const std::vector<Source>& s, float sampleRate);
	std::atomic<int> minutes{5};  // 0 = nothing kept
	std::atomic<bool> away{false};  // what is rendered now is not what is played (Export.hpp)
	double seconds() const;       // kept now
	int bars() const;             // whole bars kept, up to the last bar line
	/// Writes the last bars, up to the last bar line (or the last `sec` seconds,
	/// up to now). False: nothing kept, or already writing.
	bool save(int bars, double sec, const std::string& folder, bool float32, float gainDb);
	bool busy() const { return busy_.load(); }
	/// The files of the last save, once, when written. Empty: none.
	std::vector<std::string> done();
	size_t memory() const;  // bytes

	void quantum(int64_t frame, int n) override;

private:
	static constexpr int kTracks = 24, kBars = 1024;
	struct Track {
		std::atomic<int64_t> id{-1};
		std::atomic<int64_t> from{0};  // the first frame it holds
		std::unique_ptr<float[]> v;    // stereo, volts
		std::string name;              // UI thread
	};
	Track t_[kTracks];
	int64_t size_ = 0;  // frames of each
	float sr_ = 0.f;
	std::atomic<bool> live_{false};
	std::atomic<int64_t> head_{0};
	std::atomic<int64_t> bar_[kBars] = {};
	std::atomic<int64_t> barCount_{0};
	int64_t lastTick_ = -1;
	bool wasRunning_ = false;
	int kept_ = 0;  // the minutes of size_
	std::mutex mutex_;
	std::mutex& retire_() { return mutex_; }
	std::thread saver_;
	std::atomic<bool> busy_{false}, ready_{false};
	std::vector<std::string> files_;
};

}  // namespace appeng
