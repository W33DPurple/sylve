#pragma once
// WAV of the master, of one machine or of every one, 24 bits or 32 float, on a
// thread of its own. Started at once or on the next bar; stopped by hand or
// after N bars (a loop cut to the sample).
#include "AppEngine.hpp"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace appeng {

struct Recorder : Listener {
	enum State { IDLE, WAIT_BAR, RECORDING, ENDING };
	struct Options {
		std::string folder;     // made if needed
		std::string name = "";  // of the take; empty = date and hour
		bool onBar = true;      // starts (and stops) on a bar when the clock runs
		int bars = 0;           // 0 = until stop()
		bool float32 = false;   // else 24 bits
		float gainDb = 0.f;     // written level
		bool mixStems = false;  // export only, REC stays pre-fader
		bool loopSeam = false;  // offline loops only
	};
	struct Source {
		int64_t moduleId;  // Push Core = the master
		std::string name;  // the end of the file's name
	};
	Recorder();
	~Recorder() override;

	/// UI thread. False: already recording, no source, or the folder refused (error()).
	bool start(const std::vector<Source>& sources, const Options& o);
	void stop();    // on the bar when it started on the bar
	void stopNow();
	void follow(int64_t from, int64_t to);  // UI thread: the machine `to` takes the place of `from` in the take
	State state() const { return state_.load(); }
	double seconds() const;
	int barsDone() const { return bars_.load(); }
	std::string error();
	/// The files of the last take (complete once state() is IDLE).
	std::vector<std::string> files();
	uint32_t lost() const { return lost_.load(); }  // samples the disk did not take in time
	// for who renders faster than it plays (Export.hpp), from its thread
	uint32_t room() const;                      // samples every file can still take now
	float top() { return top_.exchange(0.f); }  // the loudest one written since the last call, volts
	void fade(double seconds);                  // what comes next goes down to nothing

	void quantum(int64_t frame, int n) override;  // audio thread

private:
	struct Track;
	void run();
	std::vector<std::shared_ptr<Track>> tracks_;
	std::mutex mutex_;
	std::thread writer_;
	std::atomic<State> state_{IDLE};
	std::atomic<bool> quit_{false}, live_{false}, stopAsk_{false};
	std::atomic<int64_t> frames_{0};
	std::atomic<int> bars_{0};
	std::atomic<uint32_t> lost_{0};
	std::atomic<float> top_{0.f};
	std::atomic<int64_t> fadeAt_{-1}, fadeLen_{1};  // samples of the take
	Options opt_;
	float sampleRate_ = 48000.f;
	int64_t clock_ = 0, from_ = -1, to_ = INT64_MAX;  // audio thread: samples since start(); where the take begins and ends, before what each source is late by
	int64_t late_ = 0;                                // the latest of them
	int64_t lastTick_ = -1;
	bool wasRunning_ = false;
	std::string error_;
	std::vector<std::string> files_;
};

}  // namespace appeng
