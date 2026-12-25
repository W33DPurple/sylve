// Essai de gain (24/12) : les vrais modules de plugin.dll, le meme patch, traites
//   rack   : par le moteur de Rack (libRack.dll), T fils, un rendez-vous par echantillon
//   blocs  : par un ordonnanceur a nous, N echantillons d'affilee par machine, T fils
// Compilation : comme tools/finale_cpu_host.cpp (+ tools/finale_cpu_rack.cpp).
//   bench <dossier plugin> <patch.json> <secondes> <genre du GEN, -2 = aucun>
#include <rack.hpp>
#include "../../src/core/Instrument.hpp"
#include "../../tools/finale_cpu_rack.hpp"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <fstream>
#include <sstream>
#include <thread>
using namespace rack;

static double now() {
	static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
	LARGE_INTEGER t;
	QueryPerformanceCounter(&t);
	return double(t.QuadPart) / double(f.QuadPart);
}
static double cpuSeconds() {
	FILETIME a, b, k, u;
	GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u);
	auto v = [](FILETIME x) { return double((uint64_t(x.dwHighDateTime) << 32) | x.dwLowDateTime) * 1e-7; };
	return v(k) + v(u);
}
static void ftz() { _mm_setcsr(_mm_getcsr() | 0x8040); }

struct Pool {
	std::vector<Module*> mods;  // la plus lourde d'abord
	std::vector<std::thread> th;
	std::atomic<uint32_t> epoch{0};
	std::atomic<int> next{0}, left{0};
	std::atomic<bool> stop{false};
	Module::ProcessArgs args;
	int n = 32;
	Context* ctx = nullptr;
	std::vector<double> cost;
	void work() {
		int i;
		while ((i = next.fetch_add(1, std::memory_order_acq_rel)) < int(mods.size())) {
			double t = now();
			Module::ProcessArgs a = args;
			for (int s = 0; s < n; s++, a.frame++)
				mods[i]->process(a);
			cost[i] += now() - t;
			left.fetch_sub(1, std::memory_order_acq_rel);
		}
	}
	void start(int threads) {
		cost.assign(mods.size(), 0.0);
		for (int k = 1; k < threads; k++)
			th.emplace_back([this, k] {
				contextSet(ctx);
				ftz();
				SetThreadAffinityMask(GetCurrentThread(), DWORD_PTR(1) << (2 * k));
				SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
				uint32_t seen = 0;
				while (!stop) {
					while (epoch.load(std::memory_order_acquire) == seen && !stop)
						_mm_pause();
					seen = epoch.load(std::memory_order_acquire);
					if (!stop)
						work();
				}
			});
	}
	void quantum() {
		left.store(int(mods.size()));
		next.store(0, std::memory_order_release);
		epoch.fetch_add(1, std::memory_order_acq_rel);
		work();
		while (left.load(std::memory_order_acquire) > 0)
			_mm_pause();
		args.frame += n;
	}
	void end() {
		stop = true;
		for (auto& t : th)
			t.join();
		th.clear();
		stop = false;
	}
};

int main(int argc, char** argv) {
	std::string pdir = argv[1];
	double secs = std::atof(argv[3]);
	int gen = std::atoi(argv[4]);
	std::string mode = argv[5];
	int threads = std::atoi(argv[6]), n = std::atoi(argv[7]);
	asset::systemDir = "C:/Program Files/VCV/Rack2Free";
	asset::userDir = pdir + "/build/fch_user";
	const float sr = 48000.f;
	Context* ctx = fch::makeRack(sr, false, mode == "rack" ? threads : 1);
	HMODULE h = LoadLibraryA((pdir + "/plugin.dll").c_str());
	if (!h)
		return std::printf("dll %lu\n", GetLastError()), 2;
	plugin::Plugin* p = new plugin::Plugin;
	p->path = pdir;
	p->handle = h;
	p->slug = p->name = "PushRack";
	reinterpret_cast<void (*)(plugin::Plugin*)>(GetProcAddress(h, "init"))(p);
	plugin::plugins.push_back(p);
	std::ifstream in(argv[2], std::ios::binary);
	std::stringstream ss;
	ss << in.rdbuf();
	json_error_t err;
	json_t* root = json_loads(ss.str().c_str(), 0, &err);
	ctx->engine->fromJson(root);
	std::vector<Module*> mods;
	for (int64_t id : ctx->engine->getModuleIds()) {
		Module* m = ctx->engine->getModule(id);
		mods.push_back(m);
		if (m->model->slug == "PushCore")
			for (size_t i = 0; i < m->paramQuantities.size(); i++)
				if (m->paramQuantities[i] && m->paramQuantities[i]->name == "Run")
					m->params[i].setValue(1.f);
	}
	ftz();
	SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
	if (mode != "rack")
		SetThreadAffinityMask(GetCurrentThread(), 1);
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
	const int block = 256;
	Pool pool;
	pool.ctx = ctx;
	pool.mods = mods;
	pool.n = n;
	pool.args.sampleRate = sr;
	pool.args.sampleTime = 1.f / sr;
	pool.args.frame = 0;
	if (mode != "rack")
		pool.start(threads);
	auto step = [&] {
		if (mode == "rack")
			ctx->engine->stepBlock(block);
		else
			for (int k = 0; k < block / n; k++)
				pool.quantum();
	};
	step();
	if (gen >= -1)
		for (Module* m : mods)
			if (m->model->slug != "PushCore") {
				Instrument* i = static_cast<Instrument*>(m);
				if (i->rackGenHas())
					i->askRack(core::RACKGEN_GEN, 222, gen);
			}
	for (int b = 0; b < int(4 * sr / block); b++)
		step();
	if (mode != "rack") {  // la plus lourde d'abord
		std::vector<int> o(mods.size());
		for (size_t i = 0; i < o.size(); i++)
			o[i] = int(i);
		std::sort(o.begin(), o.end(), [&](int a, int b) { return pool.cost[a] > pool.cost[b]; });
		std::vector<Module*> r;
		for (int i : o)
			r.push_back(pool.mods[i]);
		pool.mods = r;
		pool.cost.assign(r.size(), 0.0);
	}
	const int blocks = int(secs * sr / block);
	std::vector<double> t(blocks);
	double c0 = cpuSeconds(), w0 = now();
	for (int b = 0; b < blocks; b++) {
		double a = now();
		step();
		t[b] = (now() - a) / (block / sr) * 100;
	}
	double wall = now() - w0, cpu = cpuSeconds() - c0;
	std::sort(t.begin(), t.end());
	std::printf("%-5s fils %d bloc %3d : temps %6.1f %%  99%% des blocs sous %6.1f %%  pire %6.1f %%\n", mode.c_str(), threads, mode == "rack" ? 1 : n,
	            100 * wall / secs, t[size_t(blocks * 0.99)], t.back());
	(void)cpu;
	if (mode != "rack" && argc > 8)
		for (size_t i = 0; i < pool.mods.size(); i++)
			std::printf("   %-10s %6.1f %%\n", pool.mods[i]->model->slug.c_str(), 100 * pool.cost[i] / secs);
	std::fflush(stdout);
	TerminateProcess(GetCurrentProcess(), 0);
}
