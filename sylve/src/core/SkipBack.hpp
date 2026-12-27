#pragma once
// (lot 1212 jointures, ANALYSE_1212 chaine M6) SKIP BACK: the master kept in
// memory, always, so that a good passage played without REC is not lost: the
// last 60 seconds written to a WAV by one tap (SETS page). On option (32 MB
// of memory): off, nothing is allocated and the audio thread reads one flag.
// (corr flux F5, analyse finale G38, T47) The last 3 minutes, on by default:
// the ring holds the file's own bytes (24-bit, what the WAV gets: nothing lost),
// 3 min + 4 s of margin at the rate of the moment (48 kHz: 53 MB), allocated
// by service() on the UI thread, again (bigger) if the rate goes up.
// Pure C++17 (the standard library's threads and stdio), no Rack dependency
// (tests/test_lot1212_jointures_rec.cpp).
//
//   want(on)      any thread: memory asked or given back
//   service()     the UI thread, at every frame: allocates / frees, starts
//                 the writer thread of a keep asked, joins the one that ended
//   push(l, r)    the audio thread, every sample: into the ring (nothing
//                 allocated, locked or written to disk there)
//   askKeep()     any thread: the last `keepSeconds` (or what the ring holds)
//                 go to "<folder>/PushRack skip back <date>.wav", 24-bit
#include "SetRecorder.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <memory>
#include <string>
#include <thread>

namespace skipback {

constexpr float kKeepSeconds = 180.f;   // (corr flux F5) 3 min (60 s before)
constexpr float kMarginSeconds = 4.f;   // the audio thread writes at the head while the tail is read
constexpr size_t kFrameBytes = 6;       // 24-bit stereo, as in the file
/// The frames of the ring for `rate`.
inline size_t ringFrames(float rate) { return static_cast<size_t>((kKeepSeconds + kMarginSeconds) * (rate > 0.f ? rate : 48000.f)) + 1; }

class SkipBack {
public:
	~SkipBack() {
		if (thread_.joinable())
			thread_.join();
	}
	void setFolder(const std::string& f) { folder_ = f; }
	const std::string& folder() const { return folder_; }
	float keepSeconds = kKeepSeconds;
	float bufRate_ = 0.f;  // (corr 2212) the rate of the frames held (UI thread)

	// --- any thread ---
	void want(bool on) { want_.store(on, std::memory_order_release); }
	bool wanted() const { return want_.load(std::memory_order_acquire); }
	/// Memory there, frames going in.
	bool ready() const { return ready_.load(std::memory_order_acquire); }
	bool writing() const { return writing_.load(std::memory_order_acquire); }
	/// The last seconds to a file at `rate`. False: not ready, or one being written.
	bool askKeep(float rate) {
		if (!ready() || writing() || keep_.load(std::memory_order_acquire))
			return false;
		rate_.store(rate > 0.f ? rate : 48000.f, std::memory_order_relaxed);
		keep_.store(true, std::memory_order_release);
		return true;
	}
	/// Seconds held now.
	float heldSeconds() const {
		size_t w = w_.load(std::memory_order_acquire);
		const size_t cap = cap_.load(std::memory_order_acquire);
		size_t n = w < cap ? w : cap;
		return static_cast<float>(n) / rate_.load(std::memory_order_relaxed);
	}
	uint32_t written() const { return written_.load(std::memory_order_acquire); }
	const char* path() const { return path_; }
	bool failed() const { return failed_.load(std::memory_order_acquire); }

	// --- the audio thread ---
	void push(float l, float r) {
		if (!ready_.load(std::memory_order_acquire))
			return;
		uint8_t* p = buf_.get() + pos_ * kFrameBytes;
		setrec::encode(l, setrec::F_PCM24, p, dither_);
		setrec::encode(r, setrec::F_PCM24, p + 3, dither_);
		if (++pos_ >= capA_)
			pos_ = 0;
		w_.store(w_.load(std::memory_order_relaxed) + 1, std::memory_order_release);
	}
	/// (corr flux F5) Bytes held (0 = off), for the page and the tests.
	size_t bytes() const { return ready() ? cap_.load(std::memory_order_acquire) * kFrameBytes : 0; }
	void setRate(float rate) { rate_.store(rate > 0.f ? rate : 48000.f, std::memory_order_relaxed); }

	// --- the UI thread ---
	void service() {
		if (writing_.load(std::memory_order_acquire))
			return;
		if (thread_.joinable())
			thread_.join();
		bool want = want_.load(std::memory_order_acquire);
		const size_t need = ringFrames(rate_.load(std::memory_order_relaxed));
		// (corr flux F5) The rate went up: a bigger ring (a keep asked is written first).
		// (corr 2212) Another rate, up or down: begun again, what it held would play at the wrong pitch.
		const bool small = buf_ && !keep_.load(std::memory_order_acquire) &&
		                   (need > cap_.load(std::memory_order_relaxed) || rate_.load(std::memory_order_relaxed) != bufRate_);
		if (want && !buf_) {
			buf_.reset(new uint8_t[need * kFrameBytes]);
			cap_.store(need, std::memory_order_relaxed);
			capA_ = need;
			bufRate_ = rate_.load(std::memory_order_relaxed);
			pos_ = 0;
			w_.store(0, std::memory_order_relaxed);
			ready_.store(true, std::memory_order_release);
		}
		else if ((!want || small) && buf_) {
			// The audio thread reads `ready_` before it writes: it has seen false
			// by the next frame of the UI (a block later at most).
			if (ready_.exchange(false, std::memory_order_acq_rel))
				return;  // freed at the next call
			buf_.reset();
			cap_.store(0, std::memory_order_relaxed);
			keep_.store(false, std::memory_order_relaxed);
		}
		if (buf_ && keep_.load(std::memory_order_acquire)) {
			writing_.store(true, std::memory_order_release);
			thread_ = std::thread([this] { write(); });
		}
	}
	/// Tests: until the keep is written.
	bool waitIdle(int ms) {
		for (int i = 0; i < ms && (writing() || keep_.load()); i++) {
			service();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		service();
		return !writing() && !keep_.load();
	}

private:
	std::string folder_;
	std::unique_ptr<uint8_t[]> buf_;  // (corr flux F5) the file's bytes, 24-bit stereo
	std::atomic<size_t> w_{0};
	std::atomic<size_t> cap_{0};  // frames of the ring
	core::Dither dither_;         // (lot 10) the audio thread's
	size_t capA_ = 0, pos_ = 0;   // the audio thread's copy, its write place
	std::atomic<bool> want_{false}, ready_{false}, keep_{false}, writing_{false}, failed_{false};
	std::atomic<float> rate_{48000.f};
	std::atomic<uint32_t> written_{0};
	std::thread thread_;
	char path_[1024] = {};

	void write() {
		const float rate = rate_.load(std::memory_order_relaxed);
		const size_t end = w_.load(std::memory_order_acquire);
		const size_t cap = cap_.load(std::memory_order_acquire);
		size_t want = static_cast<size_t>(keepSeconds * rate);
		// A margin: the audio thread goes on writing at the head while the tail is read.
		const size_t margin = static_cast<size_t>(kMarginSeconds * rate);
		const size_t most = cap > margin ? cap - margin : 0;
		want = want < most ? want : most;
		const size_t held = end < cap ? end : cap;
		const size_t n = want < held ? want : held;
		std::time_t now = std::time(nullptr);
		std::tm t{};
#ifdef _WIN32
		localtime_s(&t, &now);
#else
		localtime_r(&now, &t);
#endif
		char stem[96];
		std::snprintf(stem, sizeof(stem), "PushRack skip back %04d-%02d-%02d %02d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
		              t.tm_hour, t.tm_min, t.tm_sec);
		auto exists = [](const char* p) {
			std::FILE* probe = std::fopen(p, "rb");
			if (probe)
				std::fclose(probe);
			return probe != nullptr;
		};
		bool ok = setrec::freeName(folder_.c_str(), stem, path_, sizeof(path_), exists);
		std::FILE* f = ok ? std::fopen(path_, "wb") : nullptr;
		if (f) {
			const uint32_t rateI = static_cast<uint32_t>(rate + 0.5f);
			const uint32_t bytes = static_cast<uint32_t>(n * 6);
			uint8_t h[setrec::kHeaderBytes];
			setrec::header(h, setrec::F_PCM24, rateI, bytes);
			ok = std::fwrite(h, 1, sizeof(h), f) == sizeof(h);
			uint8_t out[4096 * 6];
			size_t done = 0;
			while (ok && done < n) {
				size_t take = n - done < 4096 ? n - done : 4096;
				uint8_t* p = out;
				for (size_t k = 0; k < take; k++) {
					const uint8_t* q = buf_.get() + ((end - n + done + k) % cap) * kFrameBytes;
					for (size_t b = 0; b < kFrameBytes; b++)
						*p++ = q[b];
				}
				ok = std::fwrite(out, 1, static_cast<size_t>(p - out), f) == static_cast<size_t>(p - out);
				done += take;
			}
			std::fclose(f);
		}
		else
			ok = false;
		failed_.store(!ok, std::memory_order_release);
		written_.fetch_add(1, std::memory_order_release);
		keep_.store(false, std::memory_order_release);
		writing_.store(false, std::memory_order_release);
	}
};

}  // namespace skipback
