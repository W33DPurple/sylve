#include "Audition.hpp"
#include "../../src/machines/foret/Samples.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>

namespace appeng {

static constexpr float kLongest = 12.f;     // seconds heard of a long file
static constexpr float kLevel = 0.14f;      // the loudest 300 ms of a sound, 1 = full scale: as a machine at its usual level
static constexpr float kFadeSeconds = 0.006f;

Audition& Audition::get() {
	static Audition a;
	return a;
}

void Audition::play(const std::string& path) {
	{
		std::lock_guard<std::mutex> l(m_);
		if (quit_) return;
		if (path.empty() && !thread_.joinable()) return;
		want_ = path, asked_ = true;
		if (!thread_.joinable()) thread_ = std::thread([this] { run(); });
	}
	wake_.notify_one();
}
void Audition::close() {
	{
		std::lock_guard<std::mutex> l(m_);
		quit_ = true;
	}
	wake_.notify_one();
	if (thread_.joinable()) thread_.join();
	delete next_.exchange(nullptr);  // the card is closed by now
	delete now_;
	delete gone_;
	now_ = gone_ = nullptr;
	sweep();
}
std::string Audition::said() {
	std::lock_guard<std::mutex> l(m_);
	return said_;
}
void Audition::sweep() {
	Clip* c;
	while (trash_.pop(c)) delete c, owed_--;
}

void Audition::run() {
	std::unique_lock<std::mutex> l(m_);
	while (!quit_) {
		if (!asked_) {
			if (owed_ > 0) wake_.wait_for(l, std::chrono::milliseconds(250));
			else wake_.wait(l, [this] { return quit_ || asked_; });
		}
		sweep();
		if (quit_ || !asked_) continue;
		const std::string path = want_;
		asked_ = false;
		l.unlock();
		Clip* c = path.empty() ? new Clip : read(path);
		l.lock();
		if (!c || asked_) {  // another one was asked meanwhile
			delete c;
			continue;
		}
		owed_++;
		if (Clip* old = next_.exchange(c, std::memory_order_acq_rel)) delete old, owed_--;  // no card took it
	}
}

Audition::Clip* Audition::read(const std::string& path) {
	std::string name;
	auto tell = [&](const std::string& s) {
		std::lock_guard<std::mutex> l(m_);
		said_ = name + "  " + s;
	};
	try {
		name = std::filesystem::u8path(path).stem().u8string();
		std::vector<uint8_t> bytes;
		grain::Sample s;
		if (!foret::sampleReadBytes(std::filesystem::u8path(path), bytes, uintmax_t(16) << 20)) return tell("not found"), nullptr;
		if (!grain::parseAudio(bytes, s, kLongest) || s.frames < 2) return tell("not a WAV or AIFF it can read"), nullptr;
		auto c = std::make_unique<Clip>();
		const int n = s.frames;
		c->rate = s.rate > 1000.f ? s.rate : 48000.f;
		c->l.resize(n), c->r.resize(n);
		const int win = std::max(1, std::min(n, int(0.3f * c->rate)));
		double sum = 0.0, most = 0.0;
		float peak = 0.f;
		auto power = [&](int i) { return 0.5 * (double(c->l[i]) * c->l[i] + double(c->r[i]) * c->r[i]); };
		for (int i = 0; i < n; i++) {
			const float a = s.data[size_t(i) * 2], b = s.data[size_t(i) * 2 + 1];
			c->l[i] = std::isfinite(a) ? a : 0.f, c->r[i] = std::isfinite(b) ? b : 0.f;
			peak = std::max(peak, std::max(std::fabs(c->l[i]), std::fabs(c->r[i])));
			sum += power(i);
			if (i >= win) sum -= power(i - win);
			most = std::max(most, sum);
		}
		const float rms = float(std::sqrt(std::max(most, 0.0) / win));
		c->gain = peak > 1e-5f && rms > 1e-6f ? std::min({kLevel / rms, 0.9f / peak, 30.f}) : 0.f;
		const int out = std::min(n, int(kFadeSeconds * c->rate));  // cut short, or a file that stops dead
		for (int i = 0; i < out; i++) {
			const float g = float(i) / out;
			c->l[n - 1 - i] *= g, c->r[n - 1 - i] *= g;
		}
		char b[64];
		std::snprintf(b, sizeof(b), "%.2f s  gain %+.1f dB", n / c->rate, 20.f * std::log10(std::max(c->gain, 1e-5f)));
		tell(b);
		return c.release();
	}
	catch (...) {
		tell("could not be read");
		return nullptr;
	}
}

/// False: it is over. `fade`: on its way out.
bool Audition::add(Clip& c, float* l, float* r, int n, float rate, float* fade) {
	const double step = c.rate / rate;
	const float down = 1.f / std::max(1.f, kFadeSeconds * rate), g = 10.f * c.gain;  // 10 V = full scale
	const int last = c.frames() - 1;
	for (int k = 0; k < n; k++) {
		const int i = int(c.at);
		if (i >= last) return false;
		const float t = float(c.at - i);
		float a = g;
		if (fade) {
			if ((*fade -= down) <= 0.f) return false;
			a *= *fade;
		}
		l[k] += a * (c.l[i] + (c.l[i + 1] - c.l[i]) * t);
		r[k] += a * (c.r[i] + (c.r[i + 1] - c.r[i]) * t);
		c.at += step;
	}
	return true;
}

void Audition::mix(float* l, float* r, int n, float rate) {
	if (rate < 1000.f) return;
	if (!gone_ && next_.load(std::memory_order_acquire)) {
		Clip* c = next_.exchange(nullptr, std::memory_order_acq_rel);
		gone_ = now_, fade_ = 1.f, now_ = c;
		if (c && c->frames() > 1) played++;
	}
	if (gone_ && !add(*gone_, l, r, n, rate, &fade_) && trash_.push(gone_)) gone_ = nullptr;  // no room: at the next block
	if (now_ && !add(*now_, l, r, n, rate, nullptr) && trash_.push(now_)) now_ = nullptr;
	at_.store(now_ && now_->frames() > 1 ? float(now_->at / now_->frames()) : -1.f, std::memory_order_relaxed);
}

}  // namespace appeng
