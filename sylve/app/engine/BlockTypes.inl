// app: the block engine's state (included by Engine.cpp, inside rack::engine).
} // namespace engine
} // namespace rack
#include "Cores.hpp"
#include "AppEngine.hpp"
#include "Freeze.hpp"
#include "../../src/core/Quantum.hpp"
#ifdef _WIN32
#include <windows.h>
#include <avrt.h>
#else
#include "Unix.hpp"
#endif
#include <unordered_map>
namespace appeng {
struct CableOut {  // an output with a cable: what it gave at each sample of the last quantum
	rack::engine::Output* port;
	float v[64][16];
	uint8_t ch[64];
};
struct CableIn {  // an input with a cable: what it receives at each sample of this one
	rack::engine::Input* port;
	std::vector<CableOut*> from;
	float v[64][16];
	uint8_t ch[64];
};
}  // namespace appeng
namespace rack {
namespace engine {

struct Core {
	static constexpr int kMaxThreads = 16;
	std::vector<appeng::Slot*> order;  // the modules, the heaviest first
	std::unordered_map<Module*, appeng::Slot*> bySlot;
	std::vector<appeng::CableIn*> cin;
	std::vector<appeng::CableOut*> cout;
	uint32_t nextWho = 1, epoch = 1;
	int n = 32;               // samples of the quantum
	int have = 0, at = 0;     // the last quantum's samples not yet given out
	int64_t frame = 0;        // its first frame
	int sortIn = 0;
	appeng::Listener* listener = nullptr;

	std::vector<std::thread> threads;
	qt::Now nows[kMaxThreads];
	int threadCount = 0;
	alignas(64) std::atomic<uint32_t> gen{0};  // moves by one at each quantum
	alignas(64) std::atomic<uint64_t> ticket{0};  // the quantum (high half); 2^31 - what is left to play (low half)
	alignas(64) std::atomic<int> left{0};         // modules not finished in it
	alignas(64) std::atomic<int> sleeping{0};
	std::atomic<bool> hot{false};  // inside a block: spin, the next quantum is near
	std::atomic<bool> quit{false};
	std::atomic<int> count_{0};  // modules of the quantum
	Module::ProcessArgs args{};
	uint64_t waited = 0;  // cycles of this block spent at the rendezvous

	appeng::Feed feeds[16];
	int feedCount = 0;
	// the block's meter
	double sum = 0.0, worst = 0.0, since = 0.0;
	int count = 0;

	~Core() { stop(); for (auto& s : bySlot) delete s.second; for (auto* c : cin) delete c; for (auto* c : cout) delete c; }
	void add(Module* m);
	void remove(Module* m);
	void wire(const std::vector<Cable*>& cables);
	void stop();
	void launch(int count, Context* ctx);
	void work(int thread);
	void quantum(Engine* e);
};

