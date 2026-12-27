#pragma once
// The audio tracks of the arrangement, heard and recorded.
//
// HEARD. Everything is in memory: no file is read while it plays, and a file written faster than
// it plays (Export.hpp) hears the same thing. A piece that follows the tempo is stretched as it
// plays, its pitch kept: frames of 40 ms laid every 20 ms, each taken where it best goes on from
// the one before, around the place the bars ask for (core/TimeStretch.hpp does it for a whole
// buffer at one tempo; here the tempo may be turned, or drawn as a curve, and the sound stays on
// the bars). At the file's own tempo nothing is cut: its samples as they are.
// The clock's tick reaches the machines one quantum late and their sound reaches Core one more:
// the pieces wait as long, and start with them, to the sample.
//
// RECORDED. The card's input as it comes, before Core, from a bar line of the song on; moved back
// by what the card takes to play and to listen, so that what was played on the beat is on the beat.
//
//   Sound     a file in memory, at the engine's rate          loader thread -> UI, audio
//   Plan      the pieces, sorted, swapped whole               UI -> audio
//   appcore::audioIn   what Core adds to its channels        audio (between two quanta)
#include "AudioPlay.hpp"
#include "Timeline.hpp"
#include "../../src/core/Dither.hpp"
#include "../../src/core/SpscQueue.hpp"
#include <rack.hpp>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace appeng {

struct AudioTracks {
	// --- UI thread
	/// Where the sounds of the session go: beside it, else (it has no name yet) in `free`. Each frame.
	void place(const std::string& session, const std::string& free);
	/// Each frame: what is loaded, what is no longer used. True once when a sound asked for has just come: publish again.
	bool step(rack::engine::Module* core);
	/// The file of a piece: loaded when it is not. Never null.
	std::shared_ptr<Sound> sound(const std::string& file);
	std::string resolve(const std::string& file) const;  // its whole path
	void elsewhere(const std::string& file, const std::string& path) { was_[file] = path; }  // where it was when it was saved
	std::string shortened(const std::string& file) const;  // as it is saved: from the session's folder when it is under it
	/// The session goes to `to`: the sounds recorded for it go with it. False: one of them could not be copied.
	bool moveTo(const std::string& to, arr::Song& song);
	bool ready() const { return !waiting_; }  // every sound asked for is there, or will never be
	/// The tracks of `s`, and its pieces (`heard`: it is the song that plays), from the next quantum on. `bpm`: the tempo now.
	void publish(const arr::Song& s, float bpm, bool heard);
	/// A channel of Core with nobody on it, that no other track has; none: the first of a track, else 0.
	int freeChannel(const arr::Song& s, rack::engine::Module* core) const;

	// recording
	struct Take {
		int track = 0;
		std::string file;
		int32_t from = 0, to = 0;  // ticks of the song
		float bpm = 120.f;
		bool steady = true;        // the tempo did not move
		uint32_t lost = 0;         // samples the disk did not take in time
	};
	enum Rec { NO, WAITING, ROLLING, CLOSING };
	uint32_t armed = 0;           // a bit a track
	uint32_t hear = 0;            // the input is heard while it is armed
	std::atomic<int> trim{0};     // samples more (later) or less, by hand
	/// The armed tracks record when the song starts to play. Not empty: why not.
	std::string record(const arr::Song& s, int cardInputs, int roundTrip);
	void punchOut() { punch_ = true; }  // on the next bar line
	void cancel();                      // the song did not start
	int32_t from() const { return recT0_.load(); }  // ROLLING: the song's tick it began at
	void quit();                        // the application closes, the engine stopped: what came is written
	Rec recording() const { return Rec(rec_.load()); }
	/// What has just been recorded, one after the other.
	bool done(Take& t);
	float inPeak(int input) const { return input >= 0 && input < 8 ? inPeak_[input].load() : 0.f; }

	// --- audio thread
	struct Clock {
		bool on = false;     // the song plays
		int32_t tick = 0;    // of the song, at the end of the quantum
		int32_t bar = 96;
		bool last = false;   // it stopped by itself a tick before its end: that tick is still heard
		float bpm = 120.f;
	};
	void quantum(int64_t frame, int n, const Clock& c);
	/// The card's block, before it is rendered: `n` frames of `stride` inputs.
	void input(const float* in, int stride, int n);
	static AudioTracks& get();

private:
	struct Plan {
		Score score;
		int channel[arr::kAudioTracks] = {};
		std::vector<std::shared_ptr<Sound>> held;
	};
	void listen(int64_t frame, int n);
	void loader();
	void writer();

	// UI
	std::string session_, free_;
	std::map<std::string, std::shared_ptr<Sound>> sounds_;  // by the name the pieces give
	std::map<std::string, std::string> was_;
	std::vector<std::pair<uint64_t, std::shared_ptr<Sound>>> grave_;  // a head may still be on it: gone a second of playing later
	int waiting_ = 0;
	// loader
	std::thread loader_, writer_;
	std::mutex mutex_;
	std::condition_variable wake_;
	std::vector<std::shared_ptr<Sound>> queue_;
	// between
	std::atomic<Plan*> next_{nullptr};
	SpscQueue<Plan*, 16> dead_;
	std::atomic<rack::engine::Module*> core_{nullptr};
	std::atomic<uint64_t> gone_{0};  // samples the engine has played
	// audio
	Plan* plan_ = nullptr;
	Plan* stuck_ = nullptr;
	Voices play_;
	bool wasOn_ = false;
	int64_t straight_ = -1;  // the clock's last tick, without the swing
	float late_[16][2][64] = {};  // of the quantum before, for the one that comes
	uint32_t lateOn_ = 0;
	int lateN_ = 0;

	// recording
	struct File {
		int track = 0, in = 0;
		bool stereo = false;
		std::string path;
		FILE* f = nullptr;
		uint64_t written = 0;
		uint32_t lost = 0;
		uint64_t at = 0;
		core::Dither dither;
	};
	static constexpr uint32_t kRing = 1u << 19;  // 10 s at 48 kHz
	static constexpr int kIns = 8;
	std::unique_ptr<float[]> ringHeld_;
	std::atomic<float*> ring_{nullptr};
	std::atomic<uint64_t> w_{0};
	std::atomic<int> rec_{NO};
	std::atomic<bool> punch_{false}, cancel_{false};
	std::atomic<uint64_t> recFrom_{0}, recTo_{0};
	std::atomic<int32_t> recT0_{0}, recT1_{0};
	std::atomic<float> recBpm_{120.f};
	std::atomic<bool> recSteady_{true};
	std::atomic<int> round_{0};
	std::atomic<uint32_t> recMask_{0}, hearMask_{0};  // of tracks
	std::atomic<uint32_t> hearIn_[arr::kAudioTracks] = {};  // the input, and 16 for two
	std::atomic<float> inPeak_[kIns] = {};
	int64_t shift_ = 0;  // audio: the place in the ring of the engine's frame 0
	uint64_t mon_ = 0;   // audio: what is heard of the input
	std::vector<File> files_;  // by the UI before WAITING, then by the writer
	std::vector<Take> done_;   // mutex_
	float recRate_ = 48000.f;
};

}  // namespace appeng
