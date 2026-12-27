#pragma once
// The arrangement: what is played, kept as moves (patterns, scenes, mutes,
// solos, levels, macros, tempo), and played back. Three parts:
//   Timeline.hpp     the data and its edits (UI thread)
//   ArrangePlay.hpp  the playback (audio thread)
//   here             the rack on both sides, and what passes between the threads:
//                    a Plan swapped whole, a queue of asks, a queue of what was heard.
#include "AppEngine.hpp"
#include "ArrangePlay.hpp"
#include "../../src/core/SpscQueue.hpp"
#include "../../src/core/Instrument.hpp"
#include <string>
#include <vector>

namespace appeng {

struct Arrangement : Listener {
	struct Machine {
		int64_t id = -1;
		rack::engine::Module* m = nullptr;
		Instrument* inst = nullptr;
		int level = -1, mute = -1, solo = -1;  // params of Core
		std::string name;
		bool operator==(const Machine& b) const { return id == b.id && m == b.m && level == b.level && mute == b.mute && solo == b.solo; }
	};
	enum Source { TAKE, SONG };

	// --- UI thread
	arr::Take take;  // what is played, always (when keeping())
	arr::Song song;  // the piece: edited, saved
	/// Each frame: the machines that are there; what was heard goes into the take.
	void step(rack::engine::Module* core, const std::vector<Machine>& machines);
	bool keeping() const { return keep_.load(); }
	void keeping(bool on) { keep_ = on; }
	void refresh() { again_ = true; }  // the take was emptied: everything said again
	void wipe();                       // the take emptied by hand: kept until the next time
	bool unwipe();                     // it comes back, what was played since after it
	bool canUnwipe() const { return !wiped_.empty(); }
	/// From the bar of `at`. Not empty: why not.
	std::string play(Source s, int32_t at);
	void stop();
	void resume();               // the settings the hand took are given back
	bool playing() const { return mode_.load() != arr::Player::OFF; }
	bool waiting() const { const int m = mode_.load(); return m == arr::Player::STARTING || m == arr::Player::ARMED; }
	Source source() const { return source_; }
	int32_t pos() const { return pos_.load(); }
	int hands() const;           // how many settings the hand has
	bool hand(arr::Kind k, int64_t id) const;
	bool ended() { return ended_.exchange(false); }
	/// Before a change of `song` (its Undo), and after it.
	void keep();
	void changed();
	bool undo(bool redo);
	bool canUndo() const { return !undo_.empty(); }
	bool canRedo() const { return !redo_.empty(); }
	void loopChanged(Source s);
	bool cleared() { const bool c = cleared_; cleared_ = false; return c; }  // the take began again: the meter changed

	void save(json_t* rootJ);
	void load(json_t* rootJ);

	void quantum(int64_t frame, int n) override;  // audio thread
	static Arrangement& get();

private:
	struct Heard {  // audio -> UI
		enum Op : uint8_t { VALUE, RUN, STOP } op = VALUE;
		uint8_t kind = 0;
		int16_t inBar = 0, bar = 96;
		float v = 0.f;
		int64_t id = -1, tick = 0;
	};
	struct Cmd {  // UI -> audio, once the plan `serial` is there
		enum Op : uint8_t { PLAY, STOP, RESUME } op = STOP;
		int32_t at = 0;
		uint32_t serial = 0;
	};
	struct Plan {
		uint32_t serial = 0;
		rack::engine::Module* core = nullptr;
		int64_t coreId = -1;
		std::vector<Machine> machines;
		std::vector<float> last;  // 4 a machine, then the rack's: what was said of each
		std::unique_ptr<arr::PlayLane[]> lanes;
		int count = 0;
		int32_t len = 0, loopA = 0, loopB = 0;
		bool loop = false;
	};
	struct Rack;
	friend struct Rack;
	void publish();
	void tell(Cmd::Op op, int32_t at = 0);
	void look(Rack& r);
	bool said(float& last, float v, arr::Kind k, int64_t id);

	// UI
	std::vector<Machine> machines_;
	rack::engine::Module* core_ = nullptr;
	arr::Song played_;  // a copy of what plays
	Source source_ = SONG;
	Plan* newest_ = nullptr;
	uint32_t serial_ = 0;
	std::vector<arr::Song> undo_, redo_;
	arr::Song wiped_;
	bool cleared_ = false;
	// between
	std::atomic<Plan*> next_{nullptr};
	SpscQueue<Plan*, 16> dead_;
	SpscQueue<Cmd, 32> cmds_;
	SpscQueue<Heard, 16384> heard_;
	std::atomic<bool> keep_{true}, again_{false}, ended_{false};
	std::atomic<int> mode_{0};
	std::atomic<int32_t> pos_{0};
	// audio
	Plan* plan_ = nullptr;
	Plan* stuck_ = nullptr;
	Cmd cmd_;
	bool cmdHeld_ = false;
	arr::Player player_;
	bool wasRunning_ = false, needRun_ = true, needStop_ = false;
	int64_t lastTick_ = -1;
	int inBar_ = 0, bar_ = 96;
	int age_ = -1;  // samples since the tick, -1 = looked at
	uint32_t landings_ = 0;
};

}  // namespace appeng
