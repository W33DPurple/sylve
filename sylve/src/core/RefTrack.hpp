#pragma once
// (lot 1212 jointures, ANALYSE_1212 synthèse § 6, references M2, chaine M5)
// REF: a finished track beside the rack, at the rack's loudness, heard
// INSTEAD of the master (after ORAGE, ECORCE, the CEILING: never through
// them) while B is chosen; and the SPECTRUM of both on the pads.
// Pure C++17 (the standard library's threads), no Rack header
// (tests/test_lot1212_jointures_ref.cpp).
//
// Volume > Device > MASTER 4/4 (REF): encoder 1 FILE (the WAVs of
// Documents/Rack2/PushRack/ref, by name), 2 A/B (A = the rack, B = the
// reference), 3 TRIM (+-12 dB on top of the match), 4 MATCH (LUFS: the
// reference brought to the rack's integrated loudness, measured since the
// file came; OFF: as it is). The pads: 8 bands (SUB .. AIR), the rack in
// green, the reference in orange, both = yellow; line 4: the band where they
// part most ("LOW +4dB vs REF").
//
// Threads: the file is read and measured (BS.1770, ECORCE's meter) by a
// thread of its own (ask(), service() on the UI thread); the buffer reaches
// the audio thread by an atomic pointer, the one it replaces comes back by
// another and is freed by service(). The audio thread never allocates, waits
// or frees. The spectrum: the audio thread writes mono samples into a ring
// only while the page is up; the FFT runs in service() (the UI thread).
#include "../machines/ecorce/Loudness.hpp"
#include "../machines/insert/sons3/Fft.hpp"
#include "../machines/recolte/RecolteWav.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace reftrack {

constexpr float kMaxSeconds = 600.f;  // ten minutes at most
constexpr float kFullScale = 10.f;    // 32767 = 10 V (RECOLTE's files)

struct Buf {
	std::vector<int16_t> data;  // interleaved stereo
	int frames = 0;
	float rate = 48000.f;
	float lufs = ecorce::kNoLoudness;  // integrated, the whole file
	char name[48] = {};
};

/// The integrated loudness of a stereo int16 buffer (volts: 10 V full scale).
inline float measure(const int16_t* lr, int frames, float rate) {
	ecorce::Loudness m;
	m.setSampleRate(rate);
	const float k = kFullScale / 32767.f;
	for (int i = 0; i < frames; i++)
		m.process(lr[2 * i] * k, lr[2 * i + 1] * k);
	return m.integrated();
}

class Track {
public:
	~Track() {
		if (thread_.joinable())
			thread_.join();
		delete ready_.exchange(nullptr);
		delete playing_;
		delete trash_.exchange(nullptr);
	}

	// --- the UI thread ---
	/// Read `path` (a thread of its own). False: one is being read.
	bool ask(const std::string& path) {
		if (loading_.load(std::memory_order_acquire))
			return false;
		if (thread_.joinable())
			thread_.join();
		loading_.store(true, std::memory_order_release);
		failed_.store(false, std::memory_order_relaxed);
		thread_ = std::thread([this, path] { load(path); });
		return true;
	}
	/// At every frame: the thread that finished joined, what the audio thread gave back freed.
	void service() {
		if (!loading_.load(std::memory_order_acquire) && thread_.joinable())
			thread_.join();
		delete trash_.exchange(nullptr, std::memory_order_acq_rel);
	}
	bool loading() const { return loading_.load(std::memory_order_acquire); }
	bool failed() const { return failed_.load(std::memory_order_acquire); }
	/// Tests: until the file is read.
	bool waitLoaded(int ms) {
		for (int i = 0; i < ms && loading(); i++)
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		service();
		return !loading();
	}

	// --- the audio thread ---
	/// The file read last, taken (once); the one before goes back to service().
	void take() {
		if (!ready_.load(std::memory_order_relaxed) || trash_.load(std::memory_order_acquire))
			return;  // nothing new, or the one before not freed yet (service() frees it)
		Buf* b = ready_.exchange(nullptr, std::memory_order_acq_rel);
		if (!b)
			return;
		Buf* old = playing_;
		playing_ = b;
		pos_ = 0.0;
		shown_.store(b, std::memory_order_release);  // before the old one can be freed
		if (old)
			trash_.store(old, std::memory_order_release);
	}
	bool has() const { return playing_ != nullptr; }
	float lufs() const { return playing_ ? playing_->lufs : ecorce::kNoLoudness; }
	/// The next frame of the reference (looped) at the engine's rate, in volts.
	void next(float engineRate, float& l, float& r) {
		l = r = 0.f;
		if (!playing_ || playing_->frames < 2)
			return;
		const Buf& b = *playing_;
		int i = static_cast<int>(pos_);
		float f = static_cast<float>(pos_ - i);
		int j = i + 1 >= b.frames ? 0 : i + 1;
		const float k = kFullScale / 32767.f;
		l = k * (b.data[2 * i] + f * (b.data[2 * j] - b.data[2 * i]));
		r = k * (b.data[2 * i + 1] + f * (b.data[2 * j + 1] - b.data[2 * i + 1]));
		pos_ += b.rate / (engineRate > 1.f ? engineRate : 48000.f);
		if (pos_ >= b.frames)
			pos_ -= b.frames;
	}
	/// The name of the file that plays (any thread, for the display).
	const char* name() const {
		const Buf* b = shown_.load(std::memory_order_acquire);
		return b ? b->name : "";
	}
	float shownLufs() const {
		const Buf* b = shown_.load(std::memory_order_acquire);
		return b ? b->lufs : ecorce::kNoLoudness;
	}

private:
	std::atomic<Buf*> ready_{nullptr}, trash_{nullptr};
	std::atomic<const Buf*> shown_{nullptr};
	Buf* playing_ = nullptr;  // the audio thread's
	double pos_ = 0.0;
	std::thread thread_;
	std::atomic<bool> loading_{false}, failed_{false};

	void load(const std::string& path) {
		std::vector<int16_t> out;
		int frames = 0;
		float rate = 48000.f;
		bool cut = false;
		const int cap = static_cast<int>(kMaxSeconds * 96000.f);
		if (recolte::Wav::read(path, cap, out, frames, rate, 0, 0.f, &cut) && frames > 1) {
			Buf* b = new Buf;
			out.resize(static_cast<size_t>(frames) * 2u);
			b->data.swap(out);
			b->frames = frames;
			b->rate = rate;
			b->lufs = measure(b->data.data(), frames, rate);
			size_t s = path.find_last_of("/\\");
			std::string stem = s == std::string::npos ? path : path.substr(s + 1);
			size_t dot = stem.find_last_of('.');
			if (dot != std::string::npos)
				stem = stem.substr(0, dot);
			std::snprintf(b->name, sizeof(b->name), "%s", stem.c_str());
			delete ready_.exchange(b, std::memory_order_acq_rel);  // one never taken: dropped
		}
		else
			failed_.store(true, std::memory_order_release);
		loading_.store(false, std::memory_order_release);
	}
};

/// The gain that brings the reference (`refLufs`) to the rack (`rackLufs`),
/// with `trimDb`; 1 when either is not measured (or MATCH off: the trim only).
inline float matchGain(bool match, float rackLufs, float refLufs, float trimDb) {
	float db = trimDb;
	if (match && rackLufs > ecorce::Loudness::kLowest && refLufs > ecorce::Loudness::kLowest) {
		float d = rackLufs - refLufs;
		db += d < -24.f ? -24.f : (d > 24.f ? 24.f : d);
	}
	return std::pow(10.f, db / 20.f);
}

// --- the spectrum ------------------------------------------------------------------------------
constexpr int kBands = 8;
constexpr const char* kBandNames[kBands] = {"SUB", "LOW", "LOW MID", "MID", "MID 2", "HI MID", "PRESENCE", "AIR"};
constexpr float kBandEdges[kBands + 1] = {20.f, 60.f, 120.f, 250.f, 500.f, 1000.f, 2500.f, 6000.f, 16000.f};
constexpr int kFft = 4096;

struct Spectrum {
	// --- the audio thread: two mono rings (the rack, the reference) ---
	std::atomic<bool> on{false};
	float ringA[kFft] = {}, ringB[kFft] = {};
	std::atomic<uint32_t> w{0};
	void push(float a, float b) {
		if (!on.load(std::memory_order_relaxed))
			return;
		uint32_t i = w.load(std::memory_order_relaxed);
		ringA[i & (kFft - 1)] = a;
		ringB[i & (kFft - 1)] = b;
		w.store(i + 1, std::memory_order_release);
	}
	// --- the UI thread ---
	/// The bands in dB (0 dB = a full-scale sine), smoothed (a fall of ~20 dB/s).
	std::atomic<float> bandA[kBands], bandB[kBands];
	Spectrum() {
		for (int k = 0; k < kBands; k++) {
			bandA[k].store(-90.f);
			bandB[k].store(-90.f);
		}
	}
	/// Once the ring has turned since the last call: the FFT of both.
	void analyse(float rate, float dt) {
		uint32_t now = w.load(std::memory_order_acquire);
		if (now - lastW_ < static_cast<uint32_t>(kFft / 4))
			return;
		lastW_ = now;
		if (fft_.n != kFft) {
			fft_.init(kFft);
			buf_.assign(kFft, sons3::Cpx());
			win_.resize(kFft);
			for (int i = 0; i < kFft; i++)
				win_[static_cast<size_t>(i)] = 0.5f - 0.5f * std::cos(6.2831853f * i / (kFft - 1));
		}
		band(ringA, now, rate, dt, bandA);
		band(ringB, now, rate, dt, bandB);
	}
	/// The band where the two part most (B present): its index and A - B in dB.
	static int widest(const float* a, const float* b, float& diff) {
		int at = -1;
		diff = 0.f;
		for (int k = 0; k < kBands; k++) {
			if (b[k] < -80.f || a[k] < -80.f)
				continue;
			float d = a[k] - b[k];
			if (at < 0 || std::fabs(d) > std::fabs(diff)) {
				at = k;
				diff = d;
			}
		}
		return at;
	}
	/// A band's level as lit pads (0..8): -60 dB .. 0 dB.
	static int rows(float db) {
		int n = static_cast<int>((db + 60.f) / 7.5f + 0.5f);
		return n < 0 ? 0 : (n > 8 ? 8 : n);
	}

private:
	sons3::Fft fft_;
	std::vector<sons3::Cpx> buf_;
	std::vector<float> win_;
	uint32_t lastW_ = 0;
	void band(const float* ring, uint32_t end, float rate, float dt, std::atomic<float>* out) {
		for (int i = 0; i < kFft; i++) {
			buf_[static_cast<size_t>(i)].re = ring[(end + static_cast<uint32_t>(i)) & (kFft - 1)] / kFullScale * win_[static_cast<size_t>(i)];
			buf_[static_cast<size_t>(i)].im = 0.f;
		}
		fft_.forward(buf_.data());
		const float binHz = rate / kFft;
		for (int k = 0; k < kBands; k++) {
			int lo = static_cast<int>(kBandEdges[k] / binHz), hi = static_cast<int>(kBandEdges[k + 1] / binHz);
			lo = lo < 1 ? 1 : lo;
			hi = hi > kFft / 2 ? kFft / 2 : hi;
			double p = 0.0;
			for (int i = lo; i < hi; i++)
				p += double(buf_[static_cast<size_t>(i)].re) * buf_[static_cast<size_t>(i)].re + double(buf_[static_cast<size_t>(i)].im) * buf_[static_cast<size_t>(i)].im;
			// a full-scale sine: (N/4)^2 in its bin (the Hann window halves the amplitude)
			const double ref = double(kFft) * kFft / 16.0;
			float db = p > 1e-20 ? static_cast<float>(10.0 * std::log10(p / ref)) : -90.f;
			float was = out[k].load(std::memory_order_relaxed);
			float fall = was - 20.f * dt;
			out[k].store(db > fall ? db : fall, std::memory_order_relaxed);
		}
	}
};

}  // namespace reftrack
