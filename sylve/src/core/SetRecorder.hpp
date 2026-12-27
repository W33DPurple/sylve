#pragma once
// WAVE 3 (2026-11-05), zone SCENES: the set recorded to WAV. Pure C++17 (the
// standard library's threads and stdio), no Rack dependency
// (tests/test_scenes_v3.cpp).
//
// Push Core feeds it, at every sample, what goes to its Main out (after ORAGE
// and ECORCE, the master inserts): push(l, r). The audio thread only writes
// into a lock-free ring (allocated once, by the writer thread, before the
// first sample is taken); a writer thread drains it to the file. Nothing on
// the audio thread allocates, locks or touches the disk.
//
//   askStart / askStop   any thread (the Push gesture: Core's audio thread;
//                        the menu: the UI thread): atomic flags.
//   service()            the UI thread, at every frame (Core's widget): starts
//                        the writer thread when a start is asked, joins the one
//                        that finished. The writer thread opens the file, says
//                        `recording`, drains, and on stop writes the sizes into
//                        the header and closes.
//   The file             WAV, stereo, the engine's rate, 24-bit PCM (default)
//                        or 32-bit float; 10 V = 0 dBFS (Core's master meter);
//                        24-bit clips above 10 V, 32-bit float keeps it.
//                        "<folder>/PushRack set 2026-11-05 22-31-07.wav"; past
//                        ~3.9 GB (the WAV limit) it goes on in "... part 2.wav".
// (2026-11-19, FIX5) STEMS: with askStart(..., stems, names), the same writer
// also writes one WAV per stem beside the master, from the same sample:
// "<base> - 1 FORET.wav" ... "<base> - FX RETURNS.wav" (Push Core: each
// channel after its fader and pan, then the returns of the sends; their sum is
// the mix before the master bus). Their own ring (made by the writer thread
// the first time stems are asked, ~19 MB, kept); a frame goes into both rings
// or into neither (the files stay aligned). No stems: as before, to the byte.
#include "Dither.hpp"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
#include <thread>

namespace setrec {

enum Format { F_PCM24 = 0, F_FLOAT32 = 1, F_COUNT };
constexpr float kFullScale = 10.f;          // volts at 0 dBFS
constexpr int kHeaderBytes = 44;
constexpr uint32_t kMaxDataBytes = 4000000000u;  // under the 4 GiB of a WAV
constexpr size_t kRingFrames = size_t(1) << 20;   // ~21 s at 48 kHz, ~5 s at 192 kHz
constexpr int kMaxStems = 17;                     // (FIX5) Push Core: 16 channels (volume2) + the returns
constexpr int kStemNameLen = 24;
constexpr size_t kStemRingFrames = size_t(1) << 18;  // ~5.5 s at 48 kHz, 9 stereo stems: ~19 MB

inline int bytesPerFrame(int format) { return format == F_FLOAT32 ? 8 : 6; }

/// The 44-byte header of a stereo WAV: PCM 24-bit or IEEE float 32-bit.
inline void header(uint8_t* h, int format, uint32_t rate, uint32_t dataBytes) {
	auto u32 = [](uint8_t* p, uint32_t v) {
		p[0] = uint8_t(v);
		p[1] = uint8_t(v >> 8);
		p[2] = uint8_t(v >> 16);
		p[3] = uint8_t(v >> 24);
	};
	auto u16 = [](uint8_t* p, uint16_t v) {
		p[0] = uint8_t(v);
		p[1] = uint8_t(v >> 8);
	};
	int bpf = bytesPerFrame(format);
	std::memcpy(h, "RIFF", 4);
	u32(h + 4, 36 + dataBytes);
	std::memcpy(h + 8, "WAVEfmt ", 8);
	u32(h + 16, 16);
	u16(h + 20, format == F_FLOAT32 ? 3 : 1);
	u16(h + 22, 2);
	u32(h + 24, rate);
	u32(h + 28, rate * static_cast<uint32_t>(bpf));
	u16(h + 32, static_cast<uint16_t>(bpf));
	u16(h + 34, format == F_FLOAT32 ? 32 : 24);
	std::memcpy(h + 36, "data", 4);
	u32(h + 40, dataBytes);
}

/// One sample in volts into the file's bytes (3 or 4), little-endian.
inline int encode(float v, int format, uint8_t* out, core::Dither& dither) {
	float x = v / kFullScale;
	if (format == F_FLOAT32) {
		if (!std::isfinite(x))
			x = 0.f;
		std::memcpy(out, &x, 4);  // (the targets are little-endian)
		return 4;
	}
	if (!(x == x))
		x = 0.f;
	x = x > 1.f ? 1.f : (x < -1.f ? -1.f : x);
	int32_t s = dither.to(x);
	out[0] = uint8_t(s);
	out[1] = uint8_t(s >> 8);
	out[2] = uint8_t(s >> 16);
	return 3;
}

/// "PushRack set 2026-11-05 22-31-07" (no extension).
inline void baseName(const std::tm& t, char* out, size_t size) {
	std::snprintf(out, size, "PushRack set %04d-%02d-%02d %02d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour,
	              t.tm_min, t.tm_sec);
}

/// (v10 console, pass 2) The first name nothing holds: "<folder>/<stem>.wav",
/// then " (2)" ... " (9999)"; `exists(path)` says what is there. False past
/// them, never the name of a file that is there (the 99th was written over).
constexpr int kMostNames = 9999;
template <typename Exists>
bool freeName(const char* folder, const char* stem, char* out, size_t size, Exists exists) {
	for (int n = 1; n <= kMostNames; n++) {
		char again[16] = "";
		if (n > 1)
			std::snprintf(again, sizeof(again), " (%d)", n);
		std::snprintf(out, size, "%s/%s%s.wav", folder, stem, again);
		if (!exists(out))
			return true;
	}
	return false;
}

/// (FIX5) A stem's name as a file wants it: letters, digits, space, - and _
/// kept, anything else "_", at most kStemNameLen - 1 characters; "" -> "STEM".
inline void stemFileName(const char* in, char* out, size_t size) {
	size_t n = 0;
	for (const char* p = in ? in : ""; *p && n + 1 < size && n + 1 < static_cast<size_t>(kStemNameLen); p++) {
		char c = *p;
		bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_';
		out[n++] = ok ? c : '_';
	}
	while (n > 0 && out[n - 1] == ' ')
		n--;
	if (n == 0 && size > 4) {
		std::snprintf(out, size, "STEM");
		return;
	}
	out[n] = 0;
}

/// "REC 02:31", "REC 1:02:31".
inline void elapsedText(int64_t frames, float rate, char* out, size_t size) {
	int64_t s = rate > 0.f ? static_cast<int64_t>(static_cast<double>(frames) / rate) : 0;
	if (s >= 3600)
		std::snprintf(out, size, "REC %d:%02d:%02d", static_cast<int>(s / 3600), static_cast<int>(s / 60 % 60), static_cast<int>(s % 60));
	else
		std::snprintf(out, size, "REC %02d:%02d", static_cast<int>(s / 60), static_cast<int>(s % 60));
}

/// Single producer (the audio thread), single consumer (the writer): stereo
/// frames, a power of two of them.
struct Ring {
	std::unique_ptr<float[]> buf;
	size_t frames = 0;
	std::atomic<size_t> w{0}, r{0};

	void allocate(size_t n) {
		buf.reset(new float[n * 2]);
		frames = n;
		w.store(0);
		r.store(0);
	}
	bool push(float l, float rr) {
		size_t wi = w.load(std::memory_order_relaxed);
		if (wi - r.load(std::memory_order_acquire) >= frames)
			return false;
		size_t i = (wi & (frames - 1)) * 2;
		buf[i] = l;
		buf[i + 1] = rr;
		w.store(wi + 1, std::memory_order_release);
		return true;
	}
	/// Up to `max` frames into `out` (interleaved), how many.
	size_t pop(float* out, size_t max) {
		size_t ri = r.load(std::memory_order_relaxed);
		size_t avail = w.load(std::memory_order_acquire) - ri;
		size_t n = avail < max ? avail : max;
		for (size_t k = 0; k < n; k++) {
			size_t i = ((ri + k) & (frames - 1)) * 2;
			out[2 * k] = buf[i];
			out[2 * k + 1] = buf[i + 1];
		}
		r.store(ri + n, std::memory_order_release);
		return n;
	}
	size_t used() const { return w.load(std::memory_order_acquire) - r.load(std::memory_order_acquire); }
};

/// (FIX5) The same ring with `width` floats a frame (the stems, interleaved).
struct WideRing {
	std::unique_ptr<float[]> buf;
	size_t frames = 0;
	int width = 0;
	std::atomic<size_t> w{0}, r{0};

	void allocate(size_t n, int wd) {
		buf.reset(new float[n * static_cast<size_t>(wd)]);
		frames = n;
		width = wd;
		w.store(0);
		r.store(0);
	}
	bool room() const { return w.load(std::memory_order_relaxed) - r.load(std::memory_order_acquire) < frames; }
	/// `n` floats (n <= width; the rest of the frame is 0).
	void push(const float* in, int n) {
		size_t wi = w.load(std::memory_order_relaxed);
		float* f = &buf[(wi & (frames - 1)) * static_cast<size_t>(width)];
		for (int k = 0; k < width; k++)
			f[k] = k < n && in ? in[k] : 0.f;
		w.store(wi + 1, std::memory_order_release);
	}
	/// Exactly `n` frames (the caller knows they are there) into `out`.
	void pop(float* out, size_t n) {
		size_t ri = r.load(std::memory_order_relaxed);
		for (size_t k = 0; k < n; k++) {
			const float* f = &buf[((ri + k) & (frames - 1)) * static_cast<size_t>(width)];
			for (int c = 0; c < width; c++)
				out[k * static_cast<size_t>(width) + static_cast<size_t>(c)] = f[c];
		}
		r.store(ri + n, std::memory_order_release);
	}
};

class Recorder {
public:
	enum Error { E_NONE = 0, E_OPEN, E_WRITE };

	/// The UI thread, before anything is asked: where the files go (made by
	/// the caller), without a trailing slash.
	void setFolder(const std::string& f) { folder_ = f; }
	const std::string& folder() const { return folder_; }
	/// Tests: a smaller WAV limit (the "part 2" file).
	uint32_t maxDataBytes = kMaxDataBytes;

	~Recorder() {
		askStop();
		if (thread_.joinable())
			thread_.join();
	}

	// --- any thread ------------------------------------------------------------------
	/// A new file at `rate`, `format`. False (ignored): one records, starts,
	/// or the last one is still being finished.
	/// (FIX5) `stems` (0..kMaxStems) more files, named by `names` (copied now).
	/// (lot 1212 jointures) `base`: the file's name without ".wav" (REC SONG,
	/// BOUNCE: core/SongRec.hpp fileBase); null = "PushRack set <date>".
	bool askStart(float rate, int format, int stems = 0, const char* const* names = nullptr, const char* base = nullptr) {
		if (busy())
			return false;
		std::snprintf(baseAsked_, sizeof(baseAsked_), "%s", base ? base : "");
		stems = stems < 0 ? 0 : (stems > kMaxStems ? kMaxStems : stems);
		for (int k = 0; k < stems; k++)
			stemFileName(names ? names[k] : nullptr, stemNames_[k], sizeof(stemNames_[k]));
		stemsAsked_.store(stems, std::memory_order_relaxed);
		rate_.store(rate > 0.f ? rate : 48000.f, std::memory_order_relaxed);
		format_.store(format == F_FLOAT32 ? F_FLOAT32 : F_PCM24, std::memory_order_relaxed);
		error_.store(E_NONE, std::memory_order_relaxed);
		start_.store(true, std::memory_order_release);
		return true;
	}
	/// The end: nothing more is taken from now on; the writer finishes the file.
	void askStop() {
		start_.store(false, std::memory_order_relaxed);
		recording_.store(false, std::memory_order_release);
		stop_.store(true, std::memory_order_release);
	}
	/// (v10 console, pass 2) The sample rate is `now`: a file asked, opening or
	/// recording at another one is stopped (its header says the rate it started
	/// with). True when it was. Any thread.
	bool rateChanged(float now) {
		bool active = start_.load(std::memory_order_acquire) || recording_.load(std::memory_order_acquire)
		           || (running_.load(std::memory_order_acquire) && !stop_.load(std::memory_order_acquire));
		if (!active || std::lround(now) == std::lround(rate()))
			return false;
		askStop();
		return true;
	}
	/// Asked to start, starting, recording, or finishing a file.
	bool busy() const {
		return start_.load(std::memory_order_acquire) || recording_.load(std::memory_order_acquire)
		    || running_.load(std::memory_order_acquire);
	}
	/// The last file is being finished (stopped, the ring not yet on the disk).
	bool finishing() const { return running_.load(std::memory_order_acquire) && !recording(); }
	bool recording() const { return recording_.load(std::memory_order_acquire); }
	/// A start asked, the writer not there yet (the UI thread makes the folder).
	bool starting() const { return start_.load(std::memory_order_acquire); }
	/// (FIX5) The stems of the file being written (0: the master alone).
	int stems() const { return recording() ? stems_.load(std::memory_order_acquire) : 0; }
	/// The frames taken since the start (the display's clock).
	int64_t frames() const { return frames_.load(std::memory_order_relaxed); }
	int64_t dropped() const { return dropped_.load(std::memory_order_relaxed); }
	int64_t owed_ = 0;  // (v6, L8) frames dropped, still to write as silence (the audio thread's)
	float rate() const { return rate_.load(std::memory_order_relaxed); }
	int format() const { return format_.load(std::memory_order_relaxed); }
	int error() const { return error_.load(std::memory_order_relaxed); }
	/// The file being written, or the last one ("" none yet). Read it once
	/// `recording()` (or after): the writer writes it before.
	const char* path() const { return path_; }
	/// Bumped each time a file is finished (closed with its sizes).
	uint32_t finished() const { return finished_.load(std::memory_order_acquire); }

	// --- the audio thread, at every sample -----------------------------------------------
	void push(float l, float r) { push(l, r, nullptr); }
	/// (FIX5) With the stems' frame: 2 x stems() floats (L R of each), or null
	/// (silence in the stems). Into both rings or into neither.
	void push(float l, float r, const float* stemLR) {
		if (!recording_.load(std::memory_order_acquire))
			return;
		int st = stems_.load(std::memory_order_relaxed);
		auto full = [&]() { return (st > 0 && !stemRing_.room()) || ring_.used() >= ring_.frames; };
		// (v6, L8) The frames the disk could not take come back as silence, as
		// soon as there is room (the rest of the file moved ahead in time, the
		// stems off the master, before): a few each sample.
		for (int k = 0; k < 64 && owed_ > 0 && !full(); k++) {
			if (st > 0)
				stemRing_.push(nullptr, 2 * st);
			if (ring_.push(0.f, 0.f))
				frames_.fetch_add(1, std::memory_order_relaxed);
			owed_--;
		}
		if (full() || owed_ > 0) {
			dropped_.fetch_add(1, std::memory_order_relaxed);
			owed_++;
			return;
		}
		if (st > 0)
			stemRing_.push(stemLR, 2 * st);  // first: the master's frame says both are there
		if (ring_.push(l, r))
			frames_.fetch_add(1, std::memory_order_relaxed);
		else
			dropped_.fetch_add(1, std::memory_order_relaxed);
	}

	// --- the UI thread, at every frame -------------------------------------------------
	void service() {
		if (running_.load(std::memory_order_acquire))
			return;
		if (thread_.joinable())
			thread_.join();  // it finished
		if (!start_.load(std::memory_order_acquire))
			return;
		stop_.store(false, std::memory_order_release);
		running_.store(true, std::memory_order_release);
		thread_ = std::thread([this] { run(); });
	}
	/// Tests: until the writer thread is done (or `ms` passed).
	bool waitIdle(int ms) {
		for (int i = 0; i < ms && (running_.load() || start_.load()); i++) {
			service();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		service();
		return !running_.load() && !start_.load();
	}

private:
	std::string folder_;
	Ring ring_;
	std::thread thread_;
	std::atomic<bool> start_{false}, stop_{false}, recording_{false}, running_{false};
	std::atomic<float> rate_{48000.f};
	std::atomic<int> format_{F_PCM24};
	std::atomic<int> error_{E_NONE};
	std::atomic<int64_t> frames_{0}, dropped_{0};
	std::atomic<uint32_t> finished_{0};
	char path_[1024] = {};
	// (FIX5) the stems
	std::atomic<int> stemsAsked_{0}, stems_{0};
	char stemNames_[kMaxStems][kStemNameLen] = {};
	WideRing stemRing_;
	char baseAsked_[96] = {};  // (lot 1212 jointures) the name asked, "" = the date's

	struct File {
		std::FILE* f = nullptr;
		uint32_t data = 0;
	};

	/// `stem` >= 0: the stem's file ("<base> - <name>"), never the path shown.
	bool open(File& file, const char* base, int part, int format, uint32_t rate, int stem = -1) {
		char name[1100];
		char suffix[32] = "";
		if (part > 1)
			std::snprintf(suffix, sizeof(suffix), " part %d", part);
		char tag[kStemNameLen + 4] = "";
		if (stem >= 0)
			std::snprintf(tag, sizeof(tag), " - %s", stemNames_[stem]);
		char first[256];
		std::snprintf(first, sizeof(first), "%s%s%s", base, tag, suffix);
		// (v10 console) never over a file that is there: freeName().
		auto exists = [](const char* path) {
			std::FILE* probe = std::fopen(path, "rb");
			if (probe)
				std::fclose(probe);
			return probe != nullptr;
		};
		if (!freeName(folder_.c_str(), first, name, sizeof(name), exists))
			return false;
		file.f = std::fopen(name, "wb");
		file.data = 0;
		if (!file.f)
			return false;
		uint8_t h[kHeaderBytes];
		header(h, format, rate, 0);
		if (std::fwrite(h, 1, kHeaderBytes, file.f) != static_cast<size_t>(kHeaderBytes)) {
			std::fclose(file.f);
			file.f = nullptr;
			return false;
		}
		if (stem < 0)
			std::snprintf(path_, sizeof(path_), "%s", name);
		return true;
	}
	/// (2026-11-12, final) The header with the sizes written so far, while the
	/// file goes on (the writer thread, never the audio thread): a crash of Rack
	/// in the middle of a set leaves a file that opens, up to the last refresh.
	/// Tests: a shorter period.
public:
	double headerRefreshSeconds = 1.0;
private:
	void refreshHeader(File& file, int format, uint32_t rate) {
		if (!file.f)
			return;
		uint8_t h[kHeaderBytes];
		header(h, format, rate, file.data);
		std::fflush(file.f);
		// 64-bit positions (a long is 32 bits on Windows and a set passes 2 GB).
		// The place to come back to first: without it, nothing is touched.
#ifdef _WIN32
		long long end = _ftelli64(file.f);
#else
		long long end = static_cast<long long>(ftello(file.f));
#endif
		if (end < static_cast<long long>(kHeaderBytes))
			return;
		if (std::fseek(file.f, 0, SEEK_SET) == 0) {
			std::fwrite(h, 1, kHeaderBytes, file.f);
			std::fflush(file.f);
		}
#ifdef _WIN32
		_fseeki64(file.f, end, SEEK_SET);
#else
		fseeko(file.f, static_cast<off_t>(end), SEEK_SET);
#endif
	}
	void close(File& file, int format, uint32_t rate, bool counts = true) {
		if (!file.f)
			return;
		uint8_t h[kHeaderBytes];
		header(h, format, rate, file.data);
		std::fflush(file.f);
		std::fseek(file.f, 0, SEEK_SET);
		std::fwrite(h, 1, kHeaderBytes, file.f);
		std::fclose(file.f);
		file.f = nullptr;
		if (counts)
			finished_.fetch_add(1, std::memory_order_release);
	}
	/// (FIX5) The stems' files, closed (their sizes written).
	void closeStems(File* st, int n, int format, uint32_t rate) {
		for (int k = 0; k < n; k++)
			close(st[k], format, rate, false);
	}
	bool openStems(File* st, int n, const char* base, int part, int format, uint32_t rate) {
		for (int k = 0; k < n; k++)
			if (!open(st[k], base, part, format, rate, k)) {
				closeStems(st, k, format, rate);
				return false;
			}
		return true;
	}

	void run() {
		int format = format_.load();
		uint32_t rate = static_cast<uint32_t>(std::lround(rate_.load()));
		std::time_t now = std::time(nullptr);
		std::tm t{};
#ifdef _WIN32
		localtime_s(&t, &now);
#else
		localtime_r(&now, &t);
#endif
		char base[96];
		baseName(t, base, sizeof(base));
		if (baseAsked_[0])  // (lot 1212 jointures) REC SONG, BOUNCE: their own name
			std::snprintf(base, sizeof(base), "%s", baseAsked_);
		if (!ring_.buf)
			ring_.allocate(kRingFrames);
		ring_.r.store(ring_.w.load());  // whatever was left: gone
		// (FIX5) the stems: their ring the first time, emptied the same way
		const int nst = stemsAsked_.load(std::memory_order_relaxed);
		if (nst > 0 && !stemRing_.buf)
			stemRing_.allocate(kStemRingFrames, 2 * kMaxStems);
		if (stemRing_.buf)
			stemRing_.r.store(stemRing_.w.load());
		frames_.store(0);
		dropped_.store(0);
		owed_ = 0;
		File file;
		File st[kMaxStems];
		int part = 1;
		if (!open(file, base, part, format, rate) || !openStems(st, nst, base, part, format, rate)) {
			close(file, format, rate, false);
			error_.store(E_OPEN);
			start_.store(false, std::memory_order_release);
			running_.store(false, std::memory_order_release);
			return;
		}
		stems_.store(nst, std::memory_order_release);
		start_.store(false, std::memory_order_release);
		recording_.store(true, std::memory_order_release);
		if (stop_.load(std::memory_order_acquire))  // stopped while the file opened
			recording_.store(false, std::memory_order_release);
		constexpr size_t kChunk = 4096;
		std::unique_ptr<float[]> in(new float[kChunk * 2]);
		core::Dither dither;  // (lot 10)
		std::unique_ptr<uint8_t[]> out(new uint8_t[kChunk * 8]);
		std::unique_ptr<float[]> sin(nst > 0 ? new float[kChunk * 2 * kMaxStems] : nullptr);
		int bpf = bytesPerFrame(format);
		// (2026-11-12, final) the header kept valid while recording
		auto lastRefresh = std::chrono::steady_clock::now();
		uint32_t refreshedAt = 0;
		auto fail = [&](int err) {
			error_.store(err);
			recording_.store(false, std::memory_order_release);
			close(file, format, rate);
			closeStems(st, nst, format, rate);
			stems_.store(0, std::memory_order_release);
			running_.store(false, std::memory_order_release);
		};
		for (;;) {
			{
				auto nowT = std::chrono::steady_clock::now();
				if (file.data != refreshedAt
				    && std::chrono::duration<double>(nowT - lastRefresh).count() >= headerRefreshSeconds) {
					refreshHeader(file, format, rate);
					for (int k = 0; k < nst; k++)
						refreshHeader(st[k], format, rate);
					refreshedAt = file.data;
					lastRefresh = nowT;
				}
			}
			bool stopping = stop_.load(std::memory_order_acquire);
			size_t n = ring_.pop(in.get(), kChunk);
			if (n > 0) {
				if (nst > 0)
					stemRing_.pop(sin.get(), n);  // pushed before the master's: they are there
				size_t done = 0;
				while (done < n) {
					// Past the WAV limit: this file is closed, the next part goes on
					// (the stems' files have the master's size: they go on with it).
					uint32_t room = (maxDataBytes - file.data) / static_cast<uint32_t>(bpf);
					if (room == 0) {
						close(file, format, rate);
						closeStems(st, nst, format, rate);
						++part;
						if (!open(file, base, part, format, rate) || !openStems(st, nst, base, part, format, rate)) {
							fail(E_WRITE);
							return;
						}
						continue;
					}
					size_t take = n - done < room ? n - done : room;
					uint8_t* p = out.get();
					for (size_t k = 0; k < take; k++) {
						p += encode(in[2 * (done + k)], format, p, dither);
						p += encode(in[2 * (done + k) + 1], format, p, dither);
					}
					size_t bytes = take * static_cast<size_t>(bpf);
					if (std::fwrite(out.get(), 1, bytes, file.f) != bytes) {
						fail(E_WRITE);
						return;
					}
					for (int s = 0; s < nst; s++) {
						p = out.get();
						for (size_t k = 0; k < take; k++) {
							const float* fr = &sin[(done + k) * 2 * kMaxStems + 2 * static_cast<size_t>(s)];
							p += encode(fr[0], format, p, dither);
							p += encode(fr[1], format, p, dither);
						}
						if (std::fwrite(out.get(), 1, bytes, st[s].f) != bytes) {
							fail(E_WRITE);
							return;
						}
						st[s].data += static_cast<uint32_t>(bytes);
					}
					file.data += static_cast<uint32_t>(bytes);
					done += take;
				}
				continue;
			}
			if (stopping)
				break;  // asked to stop and nothing left in the ring
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
		close(file, format, rate);
		closeStems(st, nst, format, rate);
		stems_.store(0, std::memory_order_release);
		running_.store(false, std::memory_order_release);
	}
};

}  // namespace setrec
