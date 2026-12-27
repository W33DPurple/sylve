#pragma once
// (lot 9) ECORCE's reference: a finished track (WAV, AIFF) dropped on the panel,
// heard in the place of the master at the same loudness, on the same bar when its
// tempo is the rack's, its spectrum and its loudness beside ours, its tone for
// MATCH (Tone.hpp). Push Core's REF (core/RefTrack.hpp, Volume > Device > MASTER
// 4/4) is another one: it comes after everything, from a folder of its own.
//
// Threads: ask() starts one that reads the file and measures it; the result reaches
// the audio thread by an atomic pointer, what it replaces comes back by another and
// is freed by service() (the UI thread). The audio thread never reads a file,
// allocates, waits nor frees. At most kMaxFrames are kept (10 minutes at 48 kHz,
// 115 MB); a longer file is cut there, and it is said.
#include "Loudness.hpp"
#include "Scope.hpp"
#include "Tone.hpp"
#include "../recolte/RecolteWav.hpp"
#include "../../instruments/SampleIO.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace ecorce {

/// The tempo of a finished track: the beat, where the bars start.
struct Tempo {
	double bpm = 0.0;        // 0: none found
	double firstBar = 0.0;   // seconds
	double beatSeconds() const { return bpm > 0.0 ? 60.0 / bpm : 0.0; }
};

struct RefSound {
	static constexpr int kWave = 200;
	std::vector<int16_t> data;  // interleaved stereo, 32767 = full scale
	int frames = 0;
	float rate = 48000.f;
	float lufs = kNoLoudness;
	float tone[kMatchBands] = {};      // dB, ToneBank
	float spectrum[kSpecBands] = {};   // dB, Spectrum
	uint8_t wave[kWave] = {};          // the peaks from end to end, 255 = full scale
	Tempo tempo;
	double start = 0.0;                // seconds: its fullest part
	bool cut = false;                  // longer than kMaxFrames
	std::string path, name;
	float seconds() const { return rate > 0.f ? static_cast<float>(frames) / rate : 0.f; }
};

/// The tempo from the attacks of the lows and of the highs, 200 a second. Electronic music: one
/// tempo from end to end. `keepOn` false: given up.
template <class KeepOn>
inline Tempo tempoOf(const std::vector<int16_t>& d, int frames, float rate, KeepOn keepOn) {
	Tempo t;
	const int hop = std::max(1, static_cast<int>(std::lround(rate / 200.f)));
	const double hps = rate / hop;  // hops a second
	const int n = frames / hop;
	if (n < 200 * 8)  // under 8 s
		return t;
	std::vector<float> on(static_cast<size_t>(n), 0.f), low(static_cast<size_t>(n), 0.f), energy(static_cast<size_t>(n), 0.f);
	const float kl = 1.f - std::exp(-6.2831853f * 150.f / rate), kh = 1.f - std::exp(-6.2831853f * 4000.f / rate);
	float l1 = 0.f, l2 = 0.f, h1 = 0.f, wasLow = 0.f, wasHigh = 0.f;
	for (int h = 0; h < n; h++) {
		double eLow = 0.0, eHigh = 0.0, all = 0.0;
		for (int i = h * hop; i < (h + 1) * hop; i++) {
			const float x = (d[static_cast<size_t>(2 * i)] + d[static_cast<size_t>(2 * i + 1)]) * (0.5f / 32767.f);
			l1 += kl * (x - l1);
			l2 += kl * (l1 - l2);
			h1 += kh * (x - h1);
			eLow += l2 * l2;
			eHigh += (x - h1) * (x - h1);
			all += x * x;
		}
		const float a = static_cast<float>(std::sqrt(eLow / hop)), b = static_cast<float>(std::sqrt(eHigh / hop));
		low[static_cast<size_t>(h)] = std::max(0.f, a - wasLow);
		on[static_cast<size_t>(h)] = low[static_cast<size_t>(h)] + 0.5f * std::max(0.f, b - wasHigh);
		energy[static_cast<size_t>(h)] = static_cast<float>(all / hop);
		wasLow = a, wasHigh = b;
		if ((h & 1023) == 0 && !keepOn())
			return t;
	}
	// The lag at which the attacks fall on each other best, at one, two, four beats, 80 to 200 BPM.
	double mean = 0.0;
	for (float x : on)
		mean += x;
	mean /= n;
	if (mean < 1e-7)
		return t;
	std::vector<float> flat(on);
	for (float& x : flat)
		x = std::min(x, static_cast<float>(12.0 * mean)) - static_cast<float>(mean);
	auto likeness = [&](double lag) {
		const int k = static_cast<int>(lag);
		const float f = static_cast<float>(lag - k);
		double s = 0.0;
		for (int i = 0; i + k + 1 < n; i += 1)
			s += flat[static_cast<size_t>(i)] * ((1.f - f) * flat[static_cast<size_t>(i + k)] + f * flat[static_cast<size_t>(i + k + 1)]);
		return s / (n - k);
	};
	double best = 0.0, bestBpm = 0.0;
	std::vector<double> at(static_cast<size_t>(4.0 * hps * 60.0 / 80.0) + 3, 0.0);  // by whole hops
	const int kMost = std::min<int>(static_cast<int>(at.size()) - 1, n / 2);
	for (int k = static_cast<int>(hps * 60.0 / 200.0) - 1; k <= kMost; k++) {
		at[static_cast<size_t>(k)] = likeness(k);
		if (!keepOn())
			return t;
	}
	auto look = [&](double lag) {  // a hop either side: the lag of four beats is not a whole number of hops
		const int k = static_cast<int>(std::lround(lag));
		double m = 0.0;
		for (int j = k - 1; j <= k + 1; j++)
			if (j > 0 && j < kMost)
				m = std::max(m, at[static_cast<size_t>(j)]);
		return m;
	};
	for (double bpm = 80.0; bpm <= 200.0; bpm += 0.25) {
		const double lag = hps * 60.0 / bpm, away = (bpm - 135.0) / 60.0;
		const double s = (look(lag) + look(2.0 * lag) + look(4.0 * lag)) * std::exp(-0.35 * away * away);
		if (s > best)
			best = s, bestBpm = bpm;
	}
	if (bestBpm <= 0.0)
		return t;
	// The exact period: where the attacks fall in the beat (or in its eighths, its sixteenths: a
	// rolling bass hides the beat), a few beats at a time, and how that drifts.
	double period = hps * 60.0 / bestBpm;
	for (int round = 0; round < 4; round++) {
		const int beatsIn = round == 0 ? 8 : 16;
		const double span = beatsIn * period;
		double best2 = 0.0, drift = 0.0;
		for (int m : {1, 2, 4}) {
			double sw = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0, was = 0.0, total = 0.0;
			bool first = true;
			for (int w = 0; (w + 1) * span < n; w++) {
				double re = 0.0, im = 0.0, all = 0.0;
				for (int h = static_cast<int>(w * span); h < static_cast<int>((w + 1) * span); h++) {
					const double ph = 6.283185307179586 * m * h / period, x = on[static_cast<size_t>(h)];
					re += x * std::cos(ph), im += x * std::sin(ph), all += x;
				}
				total += all;
				const double size = std::sqrt(re * re + im * im);
				if (all <= 0.0 || size < 0.1 * all)
					continue;  // no beat here
				double ph = std::atan2(im, re) / 6.283185307179586;
				if (!first)
					ph += std::round(was - ph);
				first = false;
				was = ph;
				const double x = static_cast<double>(beatsIn) * w, g = size;
				sw += g, sx += g * x, sy += g * ph, sxx += g * x * x, sxy += g * x * ph;
			}
			const double den = sw * sxx - sx * sx;
			if (total > 0.0 && den > 1e-12 && sw / total > best2) {
				best2 = sw / total;
				drift = (sw * sxy - sx * sy) / den / m;  // beats a beat
			}
			if (!keepOn())
				return t;
		}
		if (best2 <= 0.0 || std::fabs(drift) > 0.02)
			break;
		period *= 1.0 + drift;
	}
	double bpm = hps * 60.0 / period;
	if (std::fabs(bpm - std::round(bpm)) < (n > 90.0 * hps ? 0.012 : 0.04))  // made on a grid of whole BPM
		bpm = std::round(bpm);
	period = hps * 60.0 / bpm;
	// Sure enough? All the attacks of the lows folded on one beat.
	const int bins = std::max(8, static_cast<int>(period));
	std::vector<double> fold(static_cast<size_t>(bins), 0.0);
	double re[3] = {}, im[3] = {}, all = 0.0;
	for (int h = 0; h < n; h++) {
		const double beat = h / period, part = beat - std::floor(beat), x = low[static_cast<size_t>(h)];
		fold[static_cast<size_t>(std::min(bins - 1, static_cast<int>(part * bins)))] += x;
		for (int m = 0; m < 3; m++)
			re[m] += on[static_cast<size_t>(h)] * std::cos(6.283185307179586 * beat * (1 << m)), im[m] += on[static_cast<size_t>(h)] * std::sin(6.283185307179586 * beat * (1 << m));
		all += on[static_cast<size_t>(h)];
	}
	double sure = 0.0;
	for (int m = 0; m < 3; m++)
		sure = std::max(sure, std::sqrt(re[m] * re[m] + im[m] * im[m]));
	if (all <= 0.0 || sure < 0.06 * all)
		return t;
	int top = 0;
	double most = -1.0;
	for (int b = 0; b < bins; b++) {
		const double s = fold[static_cast<size_t>(b)] + 0.7 * (fold[static_cast<size_t>((b + 1) % bins)] + fold[static_cast<size_t>((b + bins - 1) % bins)]);
		if (s > most)
			most = s, top = b;
	}
	double beat0 = (top + 0.5) / bins * period;  // hops
	{  // to the millisecond: the steepest rise of the level around it, all the beats together
		constexpr int kBack = 40, kSpan = 60;
		double rise[kSpan + 4] = {};
		const double ms = rate / 1000.0;
		for (double at0 = beat0 / hps * rate; at0 + kSpan * ms < frames; at0 += period / hps * rate)
			for (int k = 0; k < kSpan + 4; k++) {
				const int from = static_cast<int>(at0 + (k - kBack) * ms);
				double e = 0.0;
				for (int i = from; i < from + static_cast<int>(ms); i++)
					if (i >= 0 && i < frames)
						e += std::fabs(static_cast<double>(d[static_cast<size_t>(2 * i)]) + d[static_cast<size_t>(2 * i + 1)]);
				rise[k] += e;
			}
		double steep = 0.0;
		int where = kBack;
		for (int k = 0; k < kSpan; k++)
			if (rise[k + 4] - rise[k] > steep)
				steep = rise[k + 4] - rise[k], where = k + 1;
		beat0 += (where - kBack) * 0.001 * hps;
	}
	if (beat0 > period - 6.0)
		beat0 -= period;  // the file starts on its beat, a hair late
	// The first beat of the bar: a piece changes on its bar lines.
	const int beats = static_cast<int>((n - beat0) / period);
	std::vector<double> e(static_cast<size_t>(std::max(beats, 1)), 0.0);
	for (int b = 0; b < beats; b++) {
		const int a = std::max(0, static_cast<int>(beat0 + b * period)), z = std::min(n, static_cast<int>(beat0 + (b + 1) * period));
		for (int h = a; h < z; h++)
			e[static_cast<size_t>(b)] += energy[static_cast<size_t>(h)];
		e[static_cast<size_t>(b)] = std::sqrt(e[static_cast<size_t>(b)] / std::max(1, z - a));
	}
	double score[4] = {};
	for (int b = 4; b + 4 <= beats; b++) {
		double before = 0.0, after = 0.0;
		for (int k = 0; k < 4; k++)
			before += e[static_cast<size_t>(b - 1 - k)], after += e[static_cast<size_t>(b + k)];
		const double step = std::fabs(after - before);
		score[b & 3] += step * step;
	}
	int bar = 0;
	for (int k = 1; k < 4; k++)
		if (score[k] > 1.15 * score[bar])
			bar = k;
	t.bpm = bpm;
	t.firstBar = (beat0 + bar * period) / hps;
	return t;
}

class Reference {
public:
	static constexpr int kMaxFrames = 600 * 48000;
	~Reference() {
		quit_.store(true, std::memory_order_release);
		if (thread_.joinable())
			thread_.join();
		delete ready_.exchange(nullptr);
		delete playing_;
		delete trash_.exchange(nullptr);
	}

	// --- the UI thread
	/// Reads `path` on a thread of its own; "" = no reference any more. One that is being read is let go.
	void ask(const std::string& path) {
		path_ = path;
		if (thread_.joinable()) {
			quit_.store(true, std::memory_order_release);
			thread_.join();
			quit_.store(false, std::memory_order_release);
		}
		failed_.store(false, std::memory_order_relaxed);
		lost_.clear();
		if (path.empty()) {
			delete ready_.exchange(new RefSound, std::memory_order_acq_rel);  // an empty one takes its place
			return;
		}
		loading_.store(true, std::memory_order_release);
		thread_ = std::thread([this, path] { load(path); });
	}
	/// At every frame of the panel: what the audio thread gave back is freed.
	void service() {
		if (!loading_.load(std::memory_order_acquire) && thread_.joinable())
			thread_.join();
		delete trash_.exchange(nullptr, std::memory_order_acq_rel);
		if (failed_.exchange(false, std::memory_order_acq_rel)) {
			lost_ = nameOf(path_);
			if (const RefSound* s = shown())
				path_ = s->path;  // the one that plays stays the patch's
		}
	}
	/// The file the patch keeps (it may be missing: lost()).
	const std::string& path() const { return path_; }
	bool loading() const { return loading_.load(std::memory_order_acquire); }
	/// The name of the last file asked for, when it could not be read; "" otherwise.
	const std::string& lost() const { return lost_; }
	/// What plays, for the panel (until the next service()); nullptr: none.
	const RefSound* shown() const {
		const RefSound* s = shown_.load(std::memory_order_acquire);
		return s && s->frames > 1 ? s : nullptr;
	}
	static std::string nameOf(const std::string& path) {
		const size_t s = path.find_last_of("/\\");
		return s == std::string::npos ? path : path.substr(s + 1);
	}

	// --- the audio thread
	/// The one read last, taken (once). True: another one plays.
	bool take() {
		if (!ready_.load(std::memory_order_relaxed) || trash_.load(std::memory_order_acquire))
			return false;
		RefSound* b = ready_.exchange(nullptr, std::memory_order_acq_rel);
		if (!b)
			return false;
		RefSound* old = playing_;
		playing_ = b;
		pos_ = b->start * b->rate;
		fade_ = 0.f;
		posShown.store(b->frames > 0 ? static_cast<float>(pos_ / b->frames) : 0.f, std::memory_order_relaxed);
		shown_.store(b, std::memory_order_release);
		if (old)
			trash_.store(old, std::memory_order_release);
		return true;
	}
	const RefSound* sound() const { return playing_ && playing_->frames > 1 ? playing_ : nullptr; }
	/// Its bars fall on the rack's: the same tempo (or its half, its double) within 0.6 %.
	/// The length of a bar of the rack in its frames, 0 = it plays free.
	double barFrames(float bpm) const {
		const RefSound* s = sound();
		if (!s || s->tempo.bpm <= 0.0 || bpm < 20.f)
			return 0.0;
		for (double m : {1.0, 2.0, 0.5})
			if (std::fabs(s->tempo.bpm * m / bpm - 1.0) < 0.006)
				return 4.0 * 60.0 / (s->tempo.bpm * m) * s->rate;
		return 0.0;
	}
	/// Goes to the nearest place where its bar is at `phase` (0..1) as the rack's is.
	void align(double phase, double bar) {
		const RefSound* s = sound();
		if (!s || bar <= 0.0)
			return;
		const double b0 = s->tempo.firstBar * s->rate, to = b0 + (std::round((pos_ - b0) / bar - phase) + phase) * bar;
		jump(to < 0.0 ? to + bar * std::ceil(-to / bar) : to >= s->frames ? to - bar * std::ceil((to - s->frames + 1.0) / bar) : to);
	}
	/// How far from the rack's bar it is, in seconds.
	double drift(double phase, double bar) const {
		const RefSound* s = sound();
		if (!s || bar <= 0.0)
			return 0.0;
		const double x = (pos_ - s->tempo.firstBar * s->rate) / bar - phase;
		return (x - std::round(x)) * bar / s->rate;
	}
	void seek(float at01) {
		if (const RefSound* s = sound())
			jump(static_cast<double>(std::max(0.f, std::min(0.999f, at01))) * s->frames);
	}
	/// The next frame, looped, in volts.
	void next(float engineRate, float& l, float& r) {
		l = r = 0.f;
		const RefSound* s = sound();
		if (!s)
			return;
		const double step = s->rate / (engineRate > 1.f ? engineRate : 48000.f);
		at(*s, pos_, l, r);
		if (fade_ > 0.f) {  // it has just gone elsewhere: over 10 ms
			float a, b;
			at(*s, was_, a, b);
			l += fade_ * (a - l);
			r += fade_ * (b - r);
			fade_ -= 100.f / (engineRate > 1.f ? engineRate : 48000.f);
			was_ = wrap(*s, was_ + step);
		}
		pos_ = wrap(*s, pos_ + step);
		posShown.store(static_cast<float>(pos_ / s->frames), std::memory_order_relaxed);
	}
	std::atomic<float> posShown{0.f};  // 0..1, for the panel

	/// (tests, and the thread) The file read and measured; nullptr: it cannot be.
	template <class KeepOn>
	static RefSound* read(const std::string& path, KeepOn keepOn, const std::atomic<bool>* stop = nullptr) {
		std::unique_ptr<RefSound> b(new RefSound);
		bool ok = false;
		try {
			ok = recolte::Wav::read(path, kMaxFrames, b->data, b->frames, b->rate, 0, 0.f, &b->cut, uintmax_t(kMaxFrames) * 8u + 65536u, stop) || (keepOn() && readAiff(path, *b));
		}
		catch (...) {  // no memory left for it
			ok = false;
		}
		if (!ok || b->frames < 2 || !keepOn())
			return nullptr;
		b->path = path;
		b->name = nameOf(path);
		b->data.resize(static_cast<size_t>(b->frames) * 2u);
		if (!measure(*b, keepOn))
			return nullptr;
		return b.release();
	}

private:
	std::atomic<RefSound*> ready_{nullptr}, trash_{nullptr};
	std::atomic<const RefSound*> shown_{nullptr};
	RefSound* playing_ = nullptr;  // the audio thread's
	double pos_ = 0.0, was_ = 0.0;
	float fade_ = 0.f;
	std::thread thread_;
	std::atomic<bool> loading_{false}, failed_{false}, quit_{false};
	std::string path_, lost_;  // the UI thread's

	static double wrap(const RefSound& s, double p) { return p >= s.frames ? p - s.frames : p; }
	static void at(const RefSound& s, double p, float& l, float& r) {
		int i = static_cast<int>(p);
		i = i < 0 ? 0 : (i >= s.frames ? s.frames - 1 : i);
		const float f = static_cast<float>(p - i), k = kFullScaleVolts / 32767.f;
		const int16_t* a = &s.data[2 * static_cast<size_t>(i)];
		const int16_t* b = &s.data[2 * static_cast<size_t>(i + 1 >= s.frames ? 0 : i + 1)];
		l = k * (a[0] + f * (b[0] - a[0]));
		r = k * (a[1] + f * (b[1] - a[1]));
	}
	void jump(double to) {
		const RefSound* s = sound();
		if (!s)
			return;
		was_ = pos_;
		fade_ = 1.f;
		pos_ = to < 0.0 ? 0.0 : (to >= s->frames ? 0.0 : to);
	}
	static bool readAiff(const std::string& path, RefSound& b) {
		namespace fs = std::filesystem;
		const fs::path p = fs::u8path(path);
		std::error_code ec;
		const uintmax_t size = fs::file_size(p, ec);
		std::ifstream f(p, std::ios::binary);
		char head[4] = {};
		if (ec || !f || !f.read(head, 4) || std::memcmp(head, "FORM", 4) != 0)
			return false;
		std::vector<uint8_t> bytes(static_cast<size_t>(std::min<uintmax_t>(size, uintmax_t(kMaxFrames) * 8u + 65536u)));
		f.seekg(0);
		f.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
		bytes.resize(static_cast<size_t>(std::max<std::streamsize>(0, f.gcount())));
		grain::AiffIO::Info in;
		if (!grain::AiffIO::header(bytes, in) || in.channels < 1)
			return false;
		const int64_t n = in.frames();
		b.cut = n > kMaxFrames || size > bytes.size();
		b.frames = static_cast<int>(std::min<int64_t>(n, kMaxFrames));
		b.rate = static_cast<float>(in.rate);
		b.data.assign(static_cast<size_t>(b.frames) * 2u, 0);
		for (int i = 0; i < b.frames; i++)
			for (int c = 0; c < 2; c++) {
				const uint8_t* q = in.pcm + (static_cast<size_t>(i) * in.channels + std::min(c, in.channels - 1)) * in.bytesPer;
				uint32_t u = 0;
				for (int k = 0; k < in.bytesPer; k++)
					u |= static_cast<uint32_t>(q[in.little ? in.bytesPer - 1 - k : k]) << (24 - 8 * k);
				float v;
				if (in.isFloat)
					std::memcpy(&v, &u, 4);
				else
					v = static_cast<float>(static_cast<int32_t>(u)) / 2147483648.f;
				v = std::isfinite(v) ? std::max(-1.f, std::min(1.f, v)) : 0.f;
				b.data[2 * static_cast<size_t>(i) + static_cast<size_t>(c)] = static_cast<int16_t>(std::lround(v * 32767.f));
			}
		return true;
	}
	template <class KeepOn>
	static bool measure(RefSound& b, KeepOn keepOn) {
		const float k = kFullScaleVolts / 32767.f;
		std::unique_ptr<Loudness> loud(new Loudness);
		std::unique_ptr<ToneBank> bank(new ToneBank);
		loud->setSampleRate(b.rate);
		bank->setSampleRate(b.rate);
		std::vector<float> blocks;  // of 0.1 s: the level of each, then its bands (0: next to silent)
		float peak[RefSound::kWave] = {};
		for (int i = 0; i < b.frames; i++) {
			const float l = k * b.data[2 * static_cast<size_t>(i)], r = k * b.data[2 * static_cast<size_t>(i) + 1];
			loud->process(l, r);
			const int w = static_cast<int>(static_cast<int64_t>(i) * RefSound::kWave / b.frames);
			peak[w] = std::max(peak[w], std::max(std::fabs(l), std::fabs(r)));
			if (bank->process(l, r)) {
				blocks.push_back(static_cast<float>(bank->meanAll));
				for (int m = 0; m < kMatchBands; m++)
					blocks.push_back(static_cast<float>(bank->mean[m]));
				bank->restartMean();  // each block alone: the piece is weighed below, its end no more than its start
			}
			if ((i & 65535) == 0 && !keepOn())
				return false;
		}
		b.lufs = loud->integrated();
		for (int w = 0; w < RefSound::kWave; w++)
			b.wave[w] = static_cast<uint8_t>(std::min(255.f, 25.5f * peak[w]));
		const size_t row = kMatchBands + 1, count = blocks.size() / row;
		double all = 0.0, mean[kMatchBands] = {};
		for (size_t j = 0; j < count; j++)
			all += blocks[j * row] / count;
		size_t kept = 0;
		for (size_t j = 0; j < count; j++)
			if (blocks[j * row] > 0.f && blocks[j * row] >= 0.16 * all) {  // the breaks, 8 dB under the mean, do not count
				kept++;
				for (int m = 0; m < kMatchBands; m++)
					mean[m] += blocks[j * row + 1 + static_cast<size_t>(m)];
			}
		for (int m = 0; m < kMatchBands; m++)
			b.tone[m] = static_cast<float>(10.0 * std::log10((kept ? mean[m] / kept : 0.0) + 1e-12));
		// Its spectrum: up to 300 looks from end to end, the loud ones.
		Spectrum spec, look;
		const int room = b.frames - Spectrum::kFft, looks = room > 0 ? std::min(300, 1 + room / Spectrum::kFft) : 1;
		int taken = 0;
		std::vector<double> sum(kSpecBands, 0.0);
		for (int j = 0; j < looks; j++) {
			const int from = looks > 1 ? static_cast<int>(static_cast<int64_t>(room) * j / (looks - 1)) : 0;
			look.clear();
			look.look([&](int i, float& l, float& r) {
				const int at = from + i;
				if (at < b.frames)
					l = b.data[2 * static_cast<size_t>(at)] / 32767.f, r = b.data[2 * static_cast<size_t>(at) + 1] / 32767.f;
			}, b.rate, 1.0, 1.0);
			if (!keepOn())
				return false;
			if (look.both < 0.16 * 3.0 * all && looks > 1)
				continue;  // a break (3: the window, and both sides)
			taken++;
			for (int m = 0; m < kSpecBands; m++)
				sum[static_cast<size_t>(m)] += look.power[m];
		}
		for (int m = 0; m < kSpecBands; m++)
			b.spectrum[m] = static_cast<float>(10.0 * std::log10((taken ? sum[static_cast<size_t>(m)] / taken : 0.0) + 1e-12));
		b.tempo = tempoOf(b.data, b.frames, b.rate, keepOn);
		if (!keepOn())
			return false;
		// Where it starts when one asks to hear it: its fullest sixteen seconds (on a bar).
		const double unit = b.tempo.bpm > 0.0 ? 4.0 * b.tempo.beatSeconds() : 1.0, first = b.tempo.bpm > 0.0 ? std::max(0.0, b.tempo.firstBar) : 0.0;
		const int units = static_cast<int>((b.seconds() - first) / unit), span = std::max(1, static_cast<int>(16.0 / unit));
		std::vector<double> level(static_cast<size_t>(std::max(units, 1)), 0.0);
		for (size_t j = 0; j < count; j++) {
			const int u = static_cast<int>((0.1 * (j + 0.5) - first) / unit);
			if (u >= 0 && u < units)
				level[static_cast<size_t>(u)] += blocks[j * row];
		}
		double most = 0.0;
		for (int pass = 0; pass < 2; pass++)
			for (int u = 0; u + span <= units; u++) {
				double s = 0.0;
				for (int v = 0; v < span; v++)
					s += level[static_cast<size_t>(u + v)];
				if (pass == 0)
					most = std::max(most, s);
				else if (s >= 0.9 * most) {
					b.start = first + u * unit;
					return true;
				}
			}
		return true;
	}
	void load(const std::string& path) {
		RefSound* b = read(path, [this] { return !quit_.load(std::memory_order_relaxed); }, &quit_);
		if (b)
			delete ready_.exchange(b, std::memory_order_acq_rel);  // one never taken: dropped
		else if (!quit_.load(std::memory_order_relaxed))
			failed_.store(true, std::memory_order_release);
		loading_.store(false, std::memory_order_release);
	}
};

}  // namespace ecorce
