#pragma once
// The application's sound card: a device chosen among ASIO / WASAPI /
// DirectSound, the engine rendered in its callback. With no device open, a
// thread renders in real time, so that the Push, the clock and the pages live.
#include "PhonesEq.hpp"
#include <audio.hpp>
#include <engine/Module.hpp>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace appeng {

struct AudioIo : rack::audio::Port {
	AudioIo();
	~AudioIo() override;

	/// Push Core: the module heard (its main and its headphones). Any thread but the audio one.
	void setCore(rack::engine::Module* core);

	/// What the outputs of the card carry.
	std::atomic<int> cueOut{2};  // first output of the headphones (CUE), -1 = none; the main is on 0 and 1 (+ outputOffset)
	std::atomic<float> volume{1.f};
	std::atomic<bool> mono{false};  // both sides summed, on the card alone: to hear what a mix loses
	PhonesEq phones;                // the headphones made flat, on the card alone
	SideMeter sides;                // left against right, of what leaves Core
	/// The card fades to nothing and stays there (a session opened, the application closed) until quiet(false). UI thread.
	void quiet(bool on);
	/// Somebody else renders the engine (Export.hpp): the card plays silence and nothing here touches it. UI thread.
	void hold(bool on);
	bool held() const { return held_; }
	/// The card's inputs into Core's channels: input `i` of the card -> channel, side (0 left, 1 right, 2 both); -1 none.
	struct In { std::atomic<int> channel{-1}, side{2}; };
	In in[8];

	// for the screen
	std::atomic<float> peakL{0.f}, peakR{0.f};  // 1 = full scale, falling
	std::atomic<uint32_t> clips{0};             // samples cut at full scale
	std::atomic<uint32_t> silentStops{0};       // the card stopped by itself
	bool running() const { return streaming_.load(); }
	/// Samples between what is heard and what is played with it, coming in: a block each way.
	int roundTrip() { return 2 * getBlockSize(); }
	/// Milliseconds: the card's buffer and the engine's two quanta.
	float latencyMs();
	bool automatic = false;  // the card was found by autoSelect(), not chosen: gone, another one takes its place
	/// The best first choice: the card saved, else an ASIO of a Focusrite, else WASAPI's default.
	void autoSelect(bool asio = true);
	/// The owner wants no card: closed, and not opened again.
	void forget() { setDeviceId(-1), wantDriver_ = -1, wantName_.clear(); }
	/// UI thread, now and then: a device that went away is opened again when it is back.
	void service(double now);

	json_t* save();
	void load(json_t* j);

	void processBuffer(const float* input, int inputStride, float* output, int outputStride, int frames) override;
	void onStartStream() override;
	void onStopStream() override;

private:
	void idle();
	std::atomic<rack::engine::Module*> core_{nullptr};
	std::atomic<bool> streaming_{false}, quit_{false};
	std::atomic<int64_t> lastCall_{0};
	std::thread idle_;
	std::vector<float> l_, r_, cl_, cr_;
	std::vector<float> inBuf_[8];
	double checkAt_ = 0.0, goneAt_ = 0.0;
	bool had_ = false;  // a card was open since the start
	int wantDriver_ = -1;
	std::string wantName_;
	std::atomic<bool> hush_{false};
	std::mutex own_;     // of who renders: the card, the idle thread, or (hold) none of them
	bool held_ = false;
	std::vector<float> gain_;
	float now_ = 0.f;  // the volume heard: it follows the fader in 5 ms, no steps
	float fall_[2] = {};
};

}  // namespace appeng
