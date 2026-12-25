#pragma once
// What the application adds to Rack's Engine interface (app/engine/Engine.cpp):
// the block engine's settings, the sound and the cost of each machine.
#include <engine/Engine.hpp>
#include <atomic>
#include <cstdint>
#include <vector>

namespace appeng {

/// Called on the audio thread at the end of each quantum (all modules at rest).
/// `frame`: the first frame of the quantum, `n` its samples.
struct Listener {
	virtual ~Listener() = default;
	virtual void quantum(int64_t frame, int n) = 0;
	Listener* next = nullptr;  // called after it (set before setListener())
};

struct Settings {
	std::atomic<int> quantum{32};  // samples in a row: 16, 32, 64
	std::atomic<int> threads{0};   // 0 = automatic
};
Settings& settings();
int autoThreads();        // what "automatic" means on this machine
int fastCores();          // physical performance cores

/// The two first outputs of a module over the last quantum, in volts (audio
/// thread, from Listener::quantum()). Null: module unknown.
struct Slot {
	rack::engine::Module* module = nullptr;
	uint32_t who = 0;
	float outL[64] = {}, outR[64] = {};
	bool stereo = false;
	int extra[2] = {-1, -1};         // two more outputs to keep (Core: the headphones)
	float exL[64] = {}, exR[64] = {};
	// for the screen (any thread)
	std::atomic<float> load{0.f};      // share of one core, smoothed (0.1 = 10 %)
	std::atomic<float> loadPeak{0.f};  // the worst quantum of the last second
	std::atomic<float> peakL{0.f}, peakR{0.f};  // |volts|, falling
	std::atomic<struct Frozen*> frozen{nullptr};  // its sound in place of it (Freeze.hpp); set and freed by the UI thread
	void* tap = nullptr;  // what tapHook() gave for this module
	// engine only
	double cost = 0.0, worst = 0.0;
	double blockTop = 0.0;  // seconds, its longest quantum of this block
	float fallL = 0.f, fallR = 0.f;
	std::vector<struct CableIn*> ins;
	std::vector<struct CableOut*> outs;
};
Slot* slotOf(rack::engine::Module* m);  // engine locked, or audio thread

/// The sound a machine hands to Core without a cable (core::AudioLink), which
/// may not be on its outputs: `of` once at the module's adding, `read` after
/// each of its samples (false: its outputs carry it).
struct TapHook {
	void* (*of)(rack::engine::Module*) = nullptr;
	bool (*read)(void*, int64_t frame, float& l, float& r) = nullptr;
	/// Its elements' own send `bus` (0-3) at that frame; its sound (-1) or that send, said for it.
	bool (*send)(void*, int bus, int64_t frame, float& l, float& r) = nullptr;
	void (*write)(void*, int bus, int64_t frame, float l, float r) = nullptr;
};
TapHook& tapHook();
void setListener(Listener* l);  // exclusively locks the engine

/// What render() gives back: each pointer may be null; volts.
struct Out {
	float *mainL = nullptr, *mainR = nullptr;  // outputs 0 and 1 of `m`
	float *cueL = nullptr, *cueR = nullptr;    // its extra outputs
};
void render(rack::engine::Engine* e, int frames, rack::engine::Module* m, const Out& out);
/// Audio inputs for the modules: `feed` adds samples to the input `port` of
/// module `m` during the next render() (one source per port; null = none).
struct Feed {
	rack::engine::Module* m = nullptr;
	int port = 0;
	const float* data = nullptr;  // `frames` of render(), volts
	int stride = 1;
};
void setFeeds(const Feed* f, int count);  // audio thread, before render(); at most 16

/// The engine's own figures.
struct Meter {
	std::atomic<float> average{0.f};  // time taken / time available, last second
	std::atomic<float> worst{0.f};
	std::atomic<uint32_t> late{0};    // blocks over 100 % since the start
	std::atomic<int> threads{1};
};
Meter& meter();

/// The last blocks over 100 %: who took the time (UI thread reads, `count` first).
struct Late {
	double time = 0.0;     // system::getTime()
	float used = 0.f;      // of the block's time
	float wait = 0.f;      // share of the block spent waiting for the other threads
	float top = 0.f;       // the longest single quantum of a module, share of the block
	int64_t module = -1;   // whose
	int quantum = 0;
};
struct LateLog { Late l[32]; std::atomic<uint32_t> count{0}; };
LateLog& lateLog();

}  // namespace appeng
