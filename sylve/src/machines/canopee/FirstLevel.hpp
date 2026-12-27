#pragma once
// (lot2012 premiere) The level of a sound just drawn, heard before its first note.
// GEN (or CHANT's instrument, a MUTATE of SOUND) draws a sound; its trim started from
// where its engine's GEN land (PushCanopee::drawStartTrim, a table by engine) and the
// match (LevelMatch) heard its true level only from its first notes: the sounds of one
// engine spread over 15 dB, the first note came 4 to 7 dB under the rest.
// Here a worker thread renders 200 to 400 ms of THIS sound (a copy of its engine's
// params and extras in a host of its own, never the voice that plays: one note of its
// register, a middle velocity), feeds it to a copy of the layer's match as it was just
// started (the same measure, the same target and ceiling) and hands back the gain. The
// audio thread posts a job and reads the answer through one slot and an atomic state:
// no allocation, no lock, no wait there. No answer before the first note: the table's
// trim, as before. No worker (the tests, a host without the module): nothing posted.
#include "Hosts.hpp"
#include "../LevelMatch.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#ifndef __aarch64__
#include <xmmintrin.h>
#endif

namespace canopee {

struct FirstLevelJob {
	int engine = -1;
	int note = 60, velocity = 100;
	float seconds = 0.3f;
	float sampleRate = 48000.f;
	float resoGain = 1.f;
	uint32_t id = 0;
	// What it plays: the first steps of the layer's line from its first note (each step's
	// notes, velocity and gate, at the tempo), else one note held. Samples from the start.
	static constexpr int kEvents = 64, kNotes = 6;
	struct Event {
		int on = 0, off = 0;
		int8_t note[kNotes] = {};
		uint8_t n = 0, vel = 100;
	};
	Event ev[kEvents];
	int events = 0;
	float tickSamples = 1000.f;  // samples a clock tick (24 a beat): the engines' own arps and LFOs
	levelmatch::Matcher match;  // the layer's, as it was started (its target, ceiling, mode)
	float v[kMaxParams] = {};
	HostExtras extras;
};

struct FirstLevel {
	enum { FL_IDLE, FL_ASKED, FL_DONE };
	std::atomic<int> state{FL_IDLE};
	std::atomic<bool> served{false};  // a worker looks at it (FirstLevelWorker::add)
	// (21/12, review) The worker renders it now, OUTSIDE its lock: add() and remove() (Rack's
	// engine thread, the audio stopped meanwhile) never wait a render of 25 ms; remove() waits
	// for this flag alone, and the render leaves at its next look once `served` is false.
	std::atomic<bool> busy{false};
	FirstLevelJob job;                // the audio thread's while IDLE, the worker's while ASKED
	// The answer (the worker's while ASKED, the audio thread's while DONE).
	uint32_t doneId = 0;
	// A first answer after kEarlySeconds rendered (the match's first block), before the whole render (its gain alone).
	std::atomic<uint32_t> earlyId{0};
	std::atomic<float> earlyGain{0.f};
	static constexpr float kEarlySeconds = 0.1f;
	float gain = 0.f;  // 0: no answer (silent, failed)
	float costMs = 0.f;
	// What the render's match measured (the mean square of its blocks kept, K weighted) and
	// its crests: the layer's match goes on from them (the sound's own blocks refine the
	// level, they do not start it again). seconds: how much was rendered.
	float measuredZ = 0.f;
	float peakIn = 0.f, pk1 = 0.f, pk2 = 0.f;
	float seconds = 0.f;

	// --- the worker (service) ----------------------------------------------------------
	// It renders up to job.seconds (2 s: the slow pads reach their level), as long as it
	// stays within kBudgetMs of this PC's time, 150 ms at least (the slowest engine,
	// PROPHET-5, 2.7 us a sample: 20 ms for 150 ms; the others render 0.3 to 2 s).
	static constexpr float kBudgetMs = 25.f;
	static constexpr float kMinSeconds = 0.15f;
	/// True: engine `e` can be rendered apart (its sound in its params and extras).
	/// GRAINS plays a sample held in memory (POLLEN): not copied, the table's trim. ONDE's
	/// tables of the house are shared (onde::Bank); a USER, GEN or DRAWN table is not
	/// copied (the render reads ANALOG there: the level of a wavetable, not its timbre).
	static bool renderable(int e) { return e >= 0 && e < E_COUNT && e != E_GRAINS; }

	void service() {
		if (state.load(std::memory_order_acquire) != FL_ASKED)
			return;
		const auto t0 = std::chrono::steady_clock::now();
		float g = 0.f;
		const int e = job.engine;
		if (renderable(e)) {
			std::unique_ptr<Host> h = makeHost(e);
			if (h) {
				h->setSampleRate(job.sampleRate);
				for (int p = 0; p < h->count; p++)
					h->set(p, job.v[p]);
				h->extrasFrom(job.extras);
				levelmatch::Matcher m = job.match;
				const float target = m.target, ceiling = m.ceiling, room = m.earlyRoom, skip = m.peakSkip;
				m.setRate(job.sampleRate);
				m.start(target, 1.f);
				m.ceiling = ceiling;
				m.earlyRoom = room;
				m.peakSkip = skip;
				m.quick = true;
				m.every = 1;
				m.riseDb = 0.f;
				m.doneBlocks = levelmatch::Matcher::kBlocksMax;
				Context c;
				c.running = true;
				Pressure none;
				const int n = static_cast<int>(job.seconds * job.sampleRate);
				const int nMin = static_cast<int>(kMinSeconds * job.sampleRate);
				const int look = static_cast<int>(0.01f * job.sampleRate);
				const int nEarly = static_cast<int>(kEarlySeconds * job.sampleRate);
				int done = 0;
				if (job.events <= 0)
					h->noteOn(job.note, job.velocity);
				int at = 0;  // the next event to strike
				int64_t tick = 0;
				double nextTick = 0.0;
				for (int i = 0; i < n; i++) {
					if (i >= nextTick) {
						h->tick(tick++, c);
						nextTick += job.tickSamples > 1.f ? job.tickSamples : 1000.f;
					}
					for (int k = 0; k < job.events; k++) {  // a few events: the gates that fall
						const FirstLevelJob::Event& ev = job.ev[k];
						if (ev.off == i && k < at)
							for (int q = 0; q < ev.n; q++)
								h->noteOff(ev.note[q]);
					}
					while (at < job.events && job.ev[at].on <= i) {
						const FirstLevelJob::Event& ev = job.ev[at++];
						for (int q = 0; q < ev.n; q++)
							h->noteOn(ev.note[q], ev.vel);
					}
					float l = 0.f, r = 0.f;
					h->process(c, none, l, r);
					m.feed(l * job.resoGain, r * job.resoGain);
					done = i + 1;
					if (done == nEarly && m.blocks > 0 && std::isfinite(m.want)) {
						earlyGain.store(m.want, std::memory_order_relaxed);
						earlyId.store(job.id, std::memory_order_release);
					}
					if (done % look == 0) {
						// (21/12, review) the module leaves: out at once; a render that drags before
						// kMinSeconds (denormals, a heavy engine): out at four budgets, whatever it heard
						if (!served.load(std::memory_order_acquire))
							break;
						const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
						if ((done >= nMin && ms > kBudgetMs) || ms > 4.f * kBudgetMs)
							break;
					}
				}
				seconds = static_cast<float>(done) / job.sampleRate;
				const float lufs = m.measured();
				if (m.blocks > 0 && std::isfinite(m.want) && lufs > levelmatch::Matcher::kSilentLufs) {
					g = m.want;
					measuredZ = std::pow(10.f, (lufs + 0.691f) / 10.f);
					peakIn = m.peakIn;
					pk1 = m.pk1;
					pk2 = m.pk2;
				}
			}
		}
		const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
		gain = g;
		costMs = ms;
		doneId = job.id;
		state.store(FL_DONE, std::memory_order_release);
	}
};

/// The thread of every machine's FirstLevel (a look every 2 ms), as core::FreezeWorker:
/// started by the first add(), stopped by the last remove() (never the audio thread).
struct FirstLevelWorker {
	static FirstLevelWorker& get() {
		static FirstLevelWorker w;
		return w;
	}
	void add(FirstLevel* f) {
		std::lock_guard<std::mutex> lock(mu_);
		if (std::find(list_.begin(), list_.end(), f) != list_.end())
			return;
		list_.push_back(f);
		f->served.store(true, std::memory_order_release);
		if (!thread_.joinable()) {
			stop_ = false;
			thread_ = std::thread([this] { run(); });
		}
	}
	void remove(FirstLevel* f) {
		std::thread done;
		f->served.store(false, std::memory_order_release);  // (21/12, review) before the lock: its render leaves
		{
			std::lock_guard<std::mutex> lock(mu_);
			list_.erase(std::remove(list_.begin(), list_.end(), f), list_.end());
			if (list_.empty() && thread_.joinable()) {
				stop_ = true;
				done = std::move(thread_);
			}
		}
		// Its render under way (picked under the lock, before this erase): it leaves at its next
		// look (10 ms of sound, under 2 ms of this PC's time); never picked again after the erase.
		while (f->busy.load(std::memory_order_acquire))
			std::this_thread::yield();
		if (done.joinable())
			done.join();
	}
	~FirstLevelWorker() {
		std::thread done;
		{
			std::lock_guard<std::mutex> lock(mu_);
			list_.clear();
			stop_ = true;
			done = std::move(thread_);
		}
		if (done.joinable())
			done.join();
	}

private:
	std::mutex mu_;
	std::vector<FirstLevel*> list_;
	std::thread thread_;
	bool stop_ = false;
	void run() {
		// (21/12, review) as Rack's audio threads: denormals to zero (a filter's or a reverb's
		// tail rendered here was many times slower without it)
#ifndef __aarch64__
		_mm_setcsr(_mm_getcsr() | 0x8040);
#else  // FZ, the bit 24 of FPCR (Rack's system::resetFpuFlags)
		uint64_t fpcr;
		__asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
		__asm__ volatile("msr fpcr, %0" : : "r"(fpcr | (uint64_t(1) << 24)));
#endif
		for (;;) {
			FirstLevel* pick = nullptr;
			{
				// (21/12, review) the lock for the list alone, never for a render: one asked is
				// marked busy under it, then rendered outside (remove() waits for `busy`)
				std::lock_guard<std::mutex> lock(mu_);
				if (stop_)
					return;
				for (FirstLevel* f : list_)
					if (f->state.load(std::memory_order_acquire) == FirstLevel::FL_ASKED) {
						pick = f;
						pick->busy.store(true, std::memory_order_release);
						break;
					}
			}
			if (pick) {
				pick->service();
				pick->busy.store(false, std::memory_order_release);
				continue;  // another one may wait
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		}
	}
};

}  // namespace canopee
