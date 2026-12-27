#include "Rewind.hpp"
#include "../../src/core/Dither.hpp"
#include "../../src/core/Meter.hpp"
#include "../../src/core/Quantum.hpp"
#include "../../src/core/Shared.hpp"
#include <rack.hpp>
#include <cstring>
#include <ctime>
#include <map>

using namespace rack;

namespace appeng {
constexpr int kSpare = 12;  // seconds the sound may go on while a file is written

void Rewind::watch(const std::vector<Source>& s, float sr) {
	const int m = minutes.load();
	if (m != kept_ || sr != sr_) {
		if (busy_) return;
		if (live_) {  // the audio thread sees it off before the memory goes
			live_ = false;
			std::lock_guard<std::mutex> lock(retire_());
		}
		for (Track& t : t_) t.id = -1, t.v.reset();
		kept_ = m, sr_ = sr, size_ = int64_t((m * 60 + kSpare) * sr);
		head_ = 0, barCount_ = 0;
		if (m > 0) live_ = true;
	}
	if (!m) return;
	for (Track& t : t_) {
		const int64_t id = t.id;
		if (id < 0) continue;
		bool still = false;
		for (const Source& x : s) still |= x.id == id;
		if (!still && !busy_) t.id = -1;
	}
	for (const Source& x : s) {
		Track* free = nullptr;
		bool here = false;
		for (Track& t : t_) {
			if (t.id == x.id) here = true, t.name = x.name;
			else if (t.id < 0 && (!free || (t.v && !free->v))) free = &t;
		}
		if (here || !free || busy_) continue;
		if (!free->v) free->v.reset(new (std::nothrow) float[size_t(size_) * 2]);
		if (!free->v) continue;
		free->name = x.name, free->from = head_.load();
		free->id = x.id;
	}
}
double Rewind::seconds() const {
	return live_ && sr_ > 0.f ? std::min<double>(head_.load() / sr_, kept_ * 60.0) : 0.0;
}
int Rewind::bars() const {
	const int64_t n = barCount_, first = std::max<int64_t>(0, head_ - int64_t(kept_ * 60.0 * sr_));
	int k = 0;
	while (k + 1 < std::min<int64_t>(n, kBars) && bar_[(n - 2 - k) % kBars] >= first) k++;
	return k;
}
size_t Rewind::memory() const {
	size_t n = 0;
	for (const Track& t : t_) n += t.v ? size_t(size_) * 8 : 0;
	return n;
}

void Rewind::quantum(int64_t, int n) {
	if (away.load(std::memory_order_relaxed) || !live_.load(std::memory_order_acquire)) return;
	std::unique_lock<std::mutex> lock(retire_(), std::try_to_lock);
	if (!lock.owns_lock() || !live_) return;
	const int64_t head = head_.load(std::memory_order_relaxed);
	const core::Transport& t = core::Registry::get().transport;
	qt::Now* now = qt::now();
	for (int k = 0; k < n; k++) {
		if (now) now->offset = k;
		const bool runs = t.running.load();
		const int64_t tick = t.tick.load();
		if (runs && (tick != lastTick_ || !wasRunning_) && core::meter::isBarLine(tick)) {
			const int64_t c = barCount_.load(std::memory_order_relaxed);
			bar_[c % kBars].store(head + k, std::memory_order_relaxed);
			barCount_.store(c + 1, std::memory_order_release);
		}
		if (wasRunning_ && !runs) barCount_.store(0, std::memory_order_release);  // bars in a row only
		lastTick_ = tick, wasRunning_ = runs;
	}
	for (Track& tr : t_) {
		const int64_t id = tr.id.load(std::memory_order_acquire);
		if (id < 0) continue;
		engine::Module* m = APP->engine->getModule_NoLock(id);
		const Slot* s = m ? slotOf(m) : nullptr;
		int64_t at = head % size_;
		for (int k = 0; k < n; k++) {
			float* p = &tr.v[size_t(at) * 2];
			p[0] = s ? s->outL[k] : 0.f;
			p[1] = s ? (s->stereo ? s->outR[k] : s->outL[k]) : 0.f;
			if (++at == size_) at = 0;
		}
	}
	head_.store(head + n, std::memory_order_release);
}

bool Rewind::save(int bars, double sec, const std::string& folder, bool f32, float gainDb) {
	if (busy_ || !live_) return false;
	int64_t to = head_.load(), from = to - int64_t(sec * sr_);
	if (bars > 0) {
		const int64_t c = barCount_;
		bars = std::min(bars, this->bars());
		if (bars < 1) return false;
		to = bar_[(c - 1) % kBars], from = bar_[(c - 1 - bars) % kBars];
	}
	from = std::max<int64_t>({from, 0, head_.load() - int64_t(kept_ * 60.0 * sr_)});
	if (to - from < 64) return false;
	struct Job { const float* v; int64_t first; std::string path; };
	std::vector<Job> jobs;
	system::createDirectories(folder);
	char stamp[40];
	const std::time_t now = std::time(nullptr);
	std::strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", std::localtime(&now));
	std::map<std::string, int> seen;
	for (Track& t : t_) {
		if (t.id < 0 || t.from >= to) continue;
		std::string n = t.name;
		for (char& c : n) if (std::strchr("\\/:*?\"<>|", c)) c = '-';
		const int k = ++seen[n];
		if (k > 1) n += " " + std::to_string(k);
		jobs.push_back({t.v.get(), t.from, system::join(folder, std::string(stamp) + "_caught_" + n + ".wav")});
	}
	if (jobs.empty()) return false;
	if (saver_.joinable()) saver_.join();
	busy_ = true, ready_ = false, files_.clear();
	const float gain = 0.1f * std::pow(10.f, gainDb / 20.f), sr = sr_;
	const int64_t size = size_;
	saver_ = std::thread([=] {
		std::vector<std::string> ok;
		std::vector<uint8_t> out;
		for (const Job& j : jobs) {
			FILE* f = std::fopen(j.path.c_str(), "wb");
			if (!f) continue;
			const uint32_t bps = f32 ? 32 : 24, block = bps / 4, data = uint32_t((to - from) * block);
			uint8_t h[44];
			auto u32 = [&](int at, uint32_t v) { std::memcpy(h + at, &v, 4); };
			auto u16 = [&](int at, uint16_t v) { std::memcpy(h + at, &v, 2); };
			std::memcpy(h, "RIFF", 4), u32(4, 36 + data), std::memcpy(h + 8, "WAVEfmt ", 8), u32(16, 16);
			u16(20, f32 ? 3 : 1), u16(22, 2), u32(24, uint32_t(sr)), u32(28, uint32_t(sr) * block), u16(32, block), u16(34, bps);
			std::memcpy(h + 36, "data", 4), u32(40, data);
			bool good = std::fwrite(h, 1, 44, f) == 44;
			core::Dither dither;
			for (int64_t a = from; a < to && good; a += 48000) {
				const int64_t b = std::min(to, a + 48000);
				out.clear();
				for (int64_t k = a; k < b; k++)
					for (int c = 0; c < 2; c++) {
						float v = k >= j.first ? j.v[size_t(k % size) * 2 + c] * gain : 0.f;
						if (!std::isfinite(v)) v = 0.f;
						if (f32) {
							const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
							out.insert(out.end(), p, p + 4);
						}
						else {
							const int32_t x = dither.to(v);
							out.push_back(x & 255), out.push_back((x >> 8) & 255), out.push_back((x >> 16) & 255);
						}
					}
				good = std::fwrite(out.data(), 1, out.size(), f) == out.size();
			}
			good &= std::fclose(f) == 0;
			if (good && head_.load() - from < size) ok.push_back(j.path);  // else the sound caught up with the writing
			else system::remove(j.path);
		}
		files_ = ok;
		ready_ = true, busy_ = false;
	});
	return true;
}
std::vector<std::string> Rewind::done() {
	if (busy_ || !ready_.exchange(false)) return {};
	return files_.empty() ? std::vector<std::string>{""} : files_;
}
}  // namespace appeng
