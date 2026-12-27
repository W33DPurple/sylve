#pragma once
// The song written to files (WAV) faster than it plays. The card is held (AudioIo::hold) and a
// thread of its own renders the engine, one block after the other, while the recorder writes:
// the clock, the arrangement and the machines run as ever, only quicker. What it does, in order:
//   HUSH   the clock stopped, what sounded dies away
//   READY  the window starts the recorder and the arrangement (step())
//   PLAY   from the first bar line to the last tick of the piece
//   TAIL   until it is silent; what does not die (a drone) goes down in four seconds. A loop has none
//   CLOSE  the engine goes quiet before the card has it back
// With a film the thread stops at each of its images, until the window has drawn it from what has just sounded.
#include "Arrangement.hpp"
#include "Audio.hpp"
#include "Film.hpp"
#include "Recorder.hpp"
#include "Rewind.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace appeng {

struct Export {
	struct Job {
		Arrangement::Source source = Arrangement::SONG;
		int32_t from = 0, to = 0;  // ticks, on bar lines
		bool loop = false;         // cut on its last bar line
		std::vector<Recorder::Source> files;
		Recorder::Options o;       // folder, name, format, level
		rack::engine::Module* core = nullptr;
		std::shared_ptr<Film> film;  // null: the sound alone
	};
	// --- UI thread
	/// Not empty: why it cannot. `audio` and `rewind` may be null.
	std::string start(const Job& j, AudioIo* audio, Recorder* rec, Rewind* rewind);
	void cancel();     // the files begun are taken away
	bool step();       // each frame; true once: it is over, `said` tells it
	void quit();       // the application closes: over at once
	bool on() const { return on_; }
	bool ending() const { return on_ && phase_.load() >= TAIL; }
	float progress() const;   // 0..1
	double seconds() const;   // written, or of the last files
	double speed() const;     // how many times faster than it plays
	std::string said;         // the last one, in a line
	bool bad = false;         // it was not written
	std::vector<std::string> files;
	std::string film;         // the last one written, empty: none
	bool filming() const { return on_ && job_.film; }
	static Export& get();

private:
	enum Phase { HUSH, READY, PLAY, TAIL, CLOSE, OVER };
	void run();
	void finish();
	void fail(const char* why);
	void images();                   // the window: those the thread waits for
	void imagesUpTo(double seconds);  // the thread
	Job job_;
	AudioIo* audio_ = nullptr;
	Recorder* rec_ = nullptr;
	Rewind* rewind_ = nullptr;
	std::thread thread_;
	bool on_ = false, kept_ = true, open_ = false;  // open_: the recorder began files of ours
	int32_t bar_ = 96;
	double began_ = 0.0, took_ = 0.0, wrote_ = 0.0;
	uint32_t late_ = 0;
	std::string reason_;  // by the thread before OVER, by the window in READY
	std::atomic<int> phase_{OVER};
	std::atomic<bool> cancel_{false}, quit_{false};
	std::atomic<int32_t> at_{0};
	std::atomic<uint32_t> frames_{0};  // images of the window
	std::mutex gate_;
	std::condition_variable turn_;
	int64_t due_ = 0, drawn_ = 0;  // under gate_: images of the film asked for, and given
	std::string filmSaid_;         // the window: why there is no film
};

}  // namespace appeng
