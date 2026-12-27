#pragma once
// What the block engine asks of Linux and macOS where Windows has its own names (BlockCore.inl):
// a fast counter, a wait on a number, the real-time class of a thread.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <pthread.h>
#if defined __APPLE__
#include <condition_variable>
#include <mutex>
#include <mach/mach_init.h>
#include <mach/mach_time.h>
#include <mach/thread_act.h>
#include <mach/thread_policy.h>
#else
#include <climits>
#include <linux/futex.h>
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#if defined __x86_64__
#include <x86intrin.h>
#endif

namespace unixsys {

inline uint64_t tsc() {
#if defined __x86_64__
	return __rdtsc();
#else
	uint64_t t;
	__asm__ volatile("mrs %0, cntvct_el0" : "=r"(t));
	return t;
#endif
}
inline double tscPerSecond() {
	static const double hz = [] {
		using clock = std::chrono::steady_clock;
		const auto a = clock::now();
		const uint64_t t0 = tsc();
		auto b = a;
		while (b - a < std::chrono::milliseconds(20)) b = clock::now();
		return double(tsc() - t0) / std::chrono::duration<double>(b - a).count();
	}();
	return hz;
}

/// sleepOn: until `v` is no longer `seen` (it may also wake for nothing: the caller looks again).
/// wakeAll: after `v` was changed.
#if defined __APPLE__
struct Sleepers {
	std::mutex m;
	std::condition_variable c;
};
inline Sleepers& sleepers() {
	static Sleepers* s = new Sleepers;  // never destroyed: a thread may still sleep there
	return *s;
}
inline void sleepOn(std::atomic<uint32_t>& v, uint32_t seen) {
	Sleepers& s = sleepers();
	std::unique_lock<std::mutex> l(s.m);
	s.c.wait(l, [&] { return v.load(std::memory_order_seq_cst) != seen; });
}
inline void wakeAll(std::atomic<uint32_t>&) {
	Sleepers& s = sleepers();
	{ std::lock_guard<std::mutex> l(s.m); }  // who has just read the old number is asleep by now
	s.c.notify_all();
}
#else
static_assert(sizeof(std::atomic<uint32_t>) == sizeof(uint32_t), "a futex is 32 bits");
inline void sleepOn(std::atomic<uint32_t>& v, uint32_t seen) {
	syscall(SYS_futex, reinterpret_cast<uint32_t*>(&v), FUTEX_WAIT_PRIVATE, seen, nullptr, nullptr, 0);
}
inline void wakeAll(std::atomic<uint32_t>& v) {
	syscall(SYS_futex, reinterpret_cast<uint32_t*>(&v), FUTEX_WAKE_PRIVATE, INT_MAX, nullptr, nullptr, 0);
}
#endif

/// The calling thread in the real-time class; false = the system refused. `id` 0: the thread of the card itself.
inline bool realTime(int id) {
#if defined __APPLE__
	if (id == 0) return true;  // Core Audio's own thread has it already
	mach_timebase_info_data_t tb;
	mach_timebase_info(&tb);
	const double tick = 1e9 * tb.denom / tb.numer, block = 256.0 / 48000.0;
	thread_time_constraint_policy_data_t p;
	p.period = uint32_t(block * tick);
	p.computation = uint32_t(0.5 * block * tick);
	p.constraint = uint32_t(block * tick);
	p.preemptible = 1;
	return thread_policy_set(pthread_mach_thread_np(pthread_self()), THREAD_TIME_CONSTRAINT_POLICY, reinterpret_cast<thread_policy_t>(&p), THREAD_TIME_CONSTRAINT_POLICY_COUNT) == KERN_SUCCESS;
#else
	(void) id;
	sched_param p{};
	p.sched_priority = 10;
	return sched_setscheduler(0, SCHED_FIFO | SCHED_RESET_ON_FORK, &p) == 0;  // 0: this thread; what it starts does not have it
#endif
}

}  // namespace unixsys
