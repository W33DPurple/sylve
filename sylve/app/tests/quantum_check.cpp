// The cells of src/core/Quantum.hpp between modules that play a quantum in a
// row on several threads, against the same modules played sample by sample.
//   g++ -std=c++17 -O3 -march=nehalem -DPUSHRACK_APP app/tests/quantum_check.cpp app/engine/Quantum.cpp
#include "../../src/core/EnvLink.hpp"
#include "../../src/core/HarmonyLink.hpp"
#include "../../src/core/LineBus.hpp"
#include "../../src/core/MasterInsert.hpp"
#include "../../src/core/NoteLink.hpp"
#include "../../src/core/Quantum.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/Sidechain.hpp"
#include "../../src/core/VoiceBus.hpp"
#include <chrono>
#include <cstdio>
#include <functional>
#include <thread>

static int gFails = 0;
static int gChecks = 0;
#define CHECK(c)                                                        \
	do {                                                                \
		gChecks++;                                                      \
		if (!(c)) {                                                     \
			if (gFails++ < 40)                                          \
				std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); \
		}                                                               \
	} while (0)

// Written before main(), before this file's other constructors.
static qt::Timed<int> gEarly{3};
struct Early {
	Early() { gEarly.store(7); }
} gEarlyWriter;

/// The engine in small: each module on its own thread, one rendezvous per quantum.
struct Rig {
	typedef std::function<void(int64_t frame, int k)> Play;
	int n;
	std::vector<Play> mods;
	std::vector<qt::Now> nows;
	std::vector<std::thread> threads;
	std::atomic<uint32_t> gen{0};
	std::atomic<int> left{0};
	std::atomic<bool> quit{false};
	uint32_t epoch = 1;
	int64_t frame = 0;
	bool parallel;

	Rig(int n, std::vector<Play> m, bool parallel = true, int64_t frame = 0) : n(n), mods(std::move(m)), nows(mods.size()), frame(frame), parallel(parallel) {
		for (size_t i = 0; parallel && i < mods.size(); i++)
			threads.emplace_back([this, i] {
				qt::setNow(&nows[i]);
				uint32_t seen = 0;
				while (true) {
					while (gen.load(std::memory_order_acquire) == seen)
						std::this_thread::yield();
					seen++;
					if (quit.load())
						break;
					play(i);
					left.fetch_sub(1, std::memory_order_acq_rel);
				}
				qt::setNow(nullptr);
			});
	}
	~Rig() {
		quit = true;
		gen.fetch_add(1, std::memory_order_acq_rel);
		for (auto& t : threads)
			t.join();
	}
	void play(size_t i) {
		qt::Now& w = nows[i];
		w.epoch = epoch;
		w.n = n;
		w.who = static_cast<uint32_t>(i) + 1;
		for (int k = 0; k < n; k++) {
			w.offset = k;
			mods[i](frame + k, k);
		}
		w.who = 0;
	}
	void quantum() {
		if (parallel) {
			left.store(static_cast<int>(mods.size()));
			gen.fetch_add(1, std::memory_order_acq_rel);
			while (left.load(std::memory_order_acquire) > 0)
				std::this_thread::yield();
		}
		else
			for (size_t i = 0; i < mods.size(); i++) {
				qt::setNow(&nows[i]);
				play(i);
				qt::setNow(nullptr);
			}
		for (qt::Now& w : nows) {
			for (qt::CellBase* c : w.dirty)
				c->commit();
			w.dirty.clear();
		}
		qt::settlePosted();
		epoch++;
		frame += n;
	}
	void run(int quanta) {
		for (int i = 0; i < quanta; i++)
			quantum();
	}
};

/// A value that moves at irregular instants (and stands still for whole quanta).
static int wave(int64_t f) {
	if (f < 0)
		return 0;
	if ((f / 500) % 3 == 1)
		return static_cast<int>(f / 500) * 1000;
	return static_cast<int>((f * 2654435761u) >> 13 & 0x3FF) / 100 + static_cast<int>(f / 7);
}

static void sampleAccurate(int n) {
	qt::Timed<int> v{0};
	qt::Stamp st{-1};
	qt::Timed<uint32_t> hits{0};
	int64_t bad = 0, badStamp = 0, badOwn = 0, badHits = 0, neg = 0;
	auto count = [](int64_t f) { return f < 0 ? 0u : static_cast<uint32_t>(f / 37 + 1); };
	auto writer = [&](int64_t f, int) {
		if (wave(f) != wave(f - 1))
			v.store(wave(f), std::memory_order_relaxed);
		badOwn += v.load() != wave(f);
		if (f >= 2000)
			st.store(f);
		badOwn += st.load() != (f >= 2000 ? f : -1);
		if (f % 37 == 0)
			hits.fetch_add(1);
	};
	auto reader = [&](int64_t f, int) {
		bad += v.load(std::memory_order_acquire) != wave(f - n);
		const int64_t s = st.load();
		if (f - n < 2000)
			neg += s != -1;
		else
			badStamp += s != f;  // written at f - n, said on the reader's clock
		badHits += hits.load() != count(f - n);
	};
	Rig r(n, {reader, writer, reader});
	r.run(1 << 12);
	CHECK(bad == 0);
	CHECK(badStamp == 0);
	CHECK(badOwn == 0);
	CHECK(badHits == 0);
	CHECK(neg == 0);
	std::printf("n %2d: %lld samples, two readers: value %lld, stamp %lld, never %lld, counter %lld, own %lld wrong\n", n, (long long) r.frame, (long long) bad,
	            (long long) badStamp, (long long) neg, (long long) badHits, (long long) badOwn);
}

/// Stored by a thread outside the engine while it runs; read by one too.
static void outside() {
	qt::Timed<int> v{0};
	std::atomic<bool> done{false};
	int64_t back = 0, seen = 0, torn = 0;
	int last[2] = {0, 0};
	qt::Timed<int64_t> wide{0};
	auto reader = [&](int i) {
		return [&, i](int64_t, int) {
			const int x = v.load();
			if (i == 0) {
				back += x < last[0];
				seen += x != last[0];
			}
			last[i] = x;
		};
	};
	auto writer = [&](int64_t f, int) { wide.store(f | (f << 32)); };
	Rig r(32, {reader(0), reader(1), writer});
	std::atomic<int> quanta{0};
	std::thread ui([&] {
		// As long as the engine turns: a store now and then, in bursts, up to 200000.
		for (int i = 1; i <= 200000; i++) {
			if (i % 50 == 0)
				for (const int q = quanta.load(); q < 4000 && quanta.load() == q;)
					std::this_thread::yield();
			v.store(i);
			const int64_t w = wide.load();
			torn += (w >> 32) != (w & 0xFFFFFFFF);
			CHECK(v.load() == i);
		}
		done = true;
	});
	while (!done) {
		r.quantum();
		quanta++;
	}
	ui.join();
	r.run(2);
	CHECK(back == 0);
	CHECK(seen > 1000);
	CHECK(torn == 0);
	CHECK(last[0] == 200000 && last[1] == 200000);  // the last store is never lost
	std::printf("outside: %lld moves seen, %lld backwards, %lld torn\n", (long long) seen, (long long) back, (long long) torn);

	// Many short bursts: the last store of each reaches the modules at the next quantum but one at most.
	int late = 0;
	for (int i = 0; i < 3000; i++) {
		std::thread t([&] {
			v.store(-2 * i);
			v.store(-2 * i - 1);
		});
		r.quantum();
		t.join();
		r.quantum();
		r.quantum();
		late += last[0] != -2 * i - 1 || last[1] != -2 * i - 1;
	}
	CHECK(late == 0);
	{
		qt::Timed<int> gone{0};  // destroyed while posted
		gone.store(1);
	}
	r.quantum();
}

/// Two modules on one cell: nothing lost, and the cell changes hands.
static void twoWriters() {
	qt::Timed<uint32_t> hits{0};
	qt::Timed<int> v{0};
	uint32_t got = 0;
	int gotV = 0, back = 0;
	Rig r(32,
	      {[&](int64_t f, int) {
		       if (f < 32000)
			       hits.fetch_add(1);
	       },
	       [&](int64_t f, int) {
		       if (f < 32000)
			       hits.fetch_add(1);
	       },
	       [&](int64_t f, int) {
		       if (f < 320)
			       v.store(1000 + static_cast<int>(f));
	       },
	       [&](int64_t f, int) {
		       if (f >= 640)
			       v.store(2000 + static_cast<int>(f));
	       },
	       [&](int64_t f, int) {
		       back += hits.load() < got;
		       got = hits.load();
		       gotV = v.load();
		       if (f >= 640 + 32)
			       CHECK(gotV == 2000 + f - 32);
		       else if (f >= 320 + 32)
			       CHECK(gotV == 1319);
	       }});
	r.run(1000);
	CHECK(hits.load() == 64000u);
	r.run(2);
	CHECK(got == 64000u);  // two writers of a quantum: whole one quantum after the first
	CHECK(back == 0);
}

/// The buses themselves, a quantum late: every one live, none taken twice.
static void buses() {
	const int n = 32;
	// SidechainBus: three publishers that all start in the same quantum.
	{
		static core::SidechainBus& b = core::SidechainBus::get();
		int notLive = 0, noDuck = 0, wrong = 0;
		auto pub = [&](int64_t who, float depth) {
			return [&, who, depth](int64_t f, int) {
				b.publish(who, f, static_cast<float>(f % 64) * depth / 64.f);
				b.reportDuck(who, f, depth);
			};
		};
		Rig r(n, {pub(101, 0.25f), pub(102, 0.5f), pub(103, 1.f), [&](int64_t f, int) {
			          if (f < 3 * n)
				          return;
			          for (int64_t who = 101; who <= 103; who++) {
				          notLive += !b.publishes(who, f);
				          noDuck += b.duckOf(who, f) != (who == 101 ? 0.25f : who == 102 ? 0.5f : 1.f);
			          }
			          wrong += b.raw(f) != static_cast<float>((f - n) % 64) / 64.f;
		          }});
		r.run(500);
		CHECK(notLive == 0);
		CHECK(noDuck == 0);
		CHECK(wrong == 0);
		std::printf("SidechainBus: three that start together, %d not live, %d reports lost, %d envelopes wrong\n", notLive, noDuck, wrong);
	}
	// AudioLink: the audio at f, read at frame - 1 by the mixer: n + 1 late, no hole.
	{
		static core::AudioLink a;
		int64_t bad = 0, holes = 0;
		Rig r(n, {[&](int64_t f, int) { a.write(f, static_cast<float>(f % 1000), -static_cast<float>(f % 1000), false); },
		          [&](int64_t f, int) {
			          float l = 0.f, rr = 0.f;
			          if (!a.read(f - 1, l, rr))
				          holes += f > n;
			          else
				          bad += l != (f - 1 - n < 0 ? 0.f : static_cast<float>((f - 1 - n) % 1000)) || rr != -l;  // (frame 0 reads the empty cell -1: silence, as in Rack)
		          }});
		r.run(2000);
		CHECK(bad == 0);
		CHECK(holes == 0);
		std::printf("AudioLink: %lld wrong, %lld holes\n", (long long) bad, (long long) holes);
	}
	// VoiceBus: the frame said by all, the voice of one.
	{
		core::VoiceBus& b = core::VoiceBus::get();
		int64_t badFrame = 0, holes = 0, bad = 0;
		int64_t seen = -1;
		int same = 0;
		Rig r(n, {[&](int64_t f, int) { b.tickFrame(f); b.write(0, 301, f, static_cast<float>(f & 511), 1.f); badFrame += b.frame() != f; },
		          [&](int64_t f, int) {
			          b.tickFrame(f);
			          badFrame += b.frame() != f;
			          float l = 0.f, rr = 0.f;
			          if (f < 123456 + 2 * n)
				          return;
			          if (!b.read(0, l, rr, seen, same))
				          holes++;
			          else
				          bad += l != static_cast<float>((f - n) & 511);
		          },
		          [&](int64_t f, int) { badFrame += f >= 123456 + n && b.frame() != f; }},
		      true, 123456);
		r.run(2000);
		CHECK(badFrame == 0);
		CHECK(holes == 0);
		CHECK(bad == 0);
		std::printf("VoiceBus: frame %lld wrong, voice %lld wrong, %lld holes\n", (long long) badFrame, (long long) bad, (long long) holes);
	}
}

template <int M>
static void cost() {
	static qt::Timed<float> c[M];
	static std::atomic<float> a[M];
	const int n = 32, reps = 20000;
	auto ns = [](std::chrono::steady_clock::time_point t, double ops) { return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t).count() / ops; };
	volatile float sink = 0.f;
	for (int half = 0; half < 2; half++) {
		double tStore = 0, tSame = 0, tOther = 0, tOwn = 0;
		Rig r(n, {[&](int64_t f, int k) {
			          (void) k;
			          auto t = std::chrono::steady_clock::now();
			          for (int i = 0; i < M; i++)
				          c[i].store(static_cast<float>(f + i), std::memory_order_relaxed);
			          tStore += ns(t, M);
			          t = std::chrono::steady_clock::now();
			          for (int i = 0; i < M; i++)
				          c[i].store(static_cast<float>(f + i), std::memory_order_relaxed);
			          tSame += ns(t, M);
			          t = std::chrono::steady_clock::now();
			          float s = 0.f;
			          for (int i = 0; i < M; i++)
				          s += c[i].load(std::memory_order_relaxed);
			          sink = s;
			          tOwn += ns(t, M);
		          },
		          [&](int64_t, int) {
			          auto t = std::chrono::steady_clock::now();
			          float s = 0.f;
			          for (int i = 0; i < M; i++)
				          s += c[i].load(std::memory_order_relaxed);
			          sink = s;
			          tOther += ns(t, M);
		          }},
		      half == 1);
		r.run(reps / 32);
		const double k = static_cast<double>(r.frame);
		std::printf("cost, %3d cells, %s: store %.2f ns, same value %.2f, own load %.2f, other's load %.2f\n", M, half ? "two threads" : "one thread ", tStore / k, tSame / k, tOwn / k, tOther / k);
	}
	auto t = std::chrono::steady_clock::now();
	for (int j = 0; j < reps; j++)
		for (int i = 0; i < M; i++)
			a[i].store(static_cast<float>(j + i), std::memory_order_relaxed);
	const double s0 = ns(t, double(M) * reps);
	t = std::chrono::steady_clock::now();
	for (int j = 0; j < reps; j++) {
		float s = 0.f;
		for (int i = 0; i < M; i++)
			s += a[i].load(std::memory_order_relaxed);
		sink = s;
	}
	std::printf("cost, %3d std::atomic: store %.2f ns, load %.2f\n", M, s0, ns(t, double(M) * reps));
}

int main() {
	CHECK(qt::gTlsIndex < 64);
	CHECK(qt::now() == nullptr);
	CHECK(gEarly.load() == 7);
	{
		int x = 0;
		Rig r(32, {[&](int64_t, int) { x = gEarly.load(); }}, false);
		r.run(2);
		CHECK(x == 7);
	}
	for (int n : {2, 16, 32, 64})
		sampleAccurate(n);
	{  // before anybody writes it: its first value, from the very first sample
		qt::Timed<float> bpm{120.f};
		qt::Stamp never{-1000};
		int bad = 0;
		Rig r(32, {[&](int64_t, int) { bad += bpm.load() != 120.f || never.load() != -1000; }});
		r.run(3);
		CHECK(bad == 0);
	}
	outside();
	twoWriters();
	buses();
	cost<24>();
	cost<256>();
	std::printf("%d checks, %d failed\n", gChecks, gFails);
	return gFails ? 1 : 0;
}
