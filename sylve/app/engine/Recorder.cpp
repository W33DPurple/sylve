#include "Recorder.hpp"
#include "../../src/core/Instrument.hpp"
#include "AppEngine.hpp"
#include "../../src/core/MasterInsert.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/Dither.hpp"
#include "../../src/core/Meter.hpp"
#include "../../src/core/Quantum.hpp"
#include <rack.hpp>
#include <ctime>

using namespace rack;

namespace appeng {

struct Recorder::Track {
	static constexpr uint32_t kSize = 1u << 19;  // 10 s at 48 kHz: a disk that wakes up
	std::atomic<int64_t> id{-1};
	std::string path;
	FILE* f = nullptr;
	std::vector<float> ring = std::vector<float>(size_t(kSize) * 2);
	std::atomic<uint32_t> w{0}, r{0};
	uint64_t written = 0;
	int late = 0;  // samples: its sound comes that much after the clock
	Slot* slot = nullptr;
	bool float32 = false;
	float gain = 0.1f;
	std::vector<uint8_t> bytes;
	core::Dither dither;

	void header(float sr) {
		const uint32_t bps = float32 ? 32 : 24, block = bps / 8 * 2;
		const uint32_t data = uint32_t(std::min<uint64_t>(written * block, 0xFFFFFF00u - 36u));
		uint8_t h[44];
		auto u32 = [&](int at, uint32_t v) { std::memcpy(h + at, &v, 4); };
		auto u16 = [&](int at, uint16_t v) { std::memcpy(h + at, &v, 2); };
		std::memcpy(h, "RIFF", 4), u32(4, 36 + data), std::memcpy(h + 8, "WAVEfmt ", 8), u32(16, 16);
		u16(20, float32 ? 3 : 1), u16(22, 2), u32(24, uint32_t(sr)), u32(28, uint32_t(sr) * block), u16(32, block), u16(34, bps);
		std::memcpy(h + 36, "data", 4), u32(40, data);
		std::fseek(f, 0, SEEK_SET);
		std::fwrite(h, 1, 44, f);
		std::fseek(f, 0, SEEK_END);
	}
	// The last bar line is known only when it passes. Keep the final 3 ms
	// in the ring until then, even when the writer drains at the boundary.
	uint32_t seam = 0;
	bool drain(bool end) {
		uint32_t a = r.load(std::memory_order_relaxed), b = w.load(std::memory_order_acquire);
		if (!end && seam) {
			if (b - a <= seam) return false;
			b -= seam;
		}
		if (a == b) return false;
		bytes.clear();
		for (; a != b; a++)
			for (int c = 0; c < 2; c++) {
				float v = ring[size_t(a % kSize) * 2 + c] * gain;
				if (!std::isfinite(v)) v = 0.f;
				if (seam) {
					// Smooth to zero on both sides, with a much shorter attack.
					const uint64_t frame = written + bytes.size() / (float32 ? 8 : 6);
					const uint32_t attack = seam / 10;
					if (frame < attack || (end && b - a <= seam)) {
						const float x = frame < attack ? float(frame) / attack : float(b - a - 1) / seam;
						v *= x * x * (3.f - 2.f * x);
					}
				}
				if (float32) {
					const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
					bytes.insert(bytes.end(), p, p + 4);
				}
				else {
					const int32_t x = dither.to(v);
					bytes.push_back(x & 255), bytes.push_back((x >> 8) & 255), bytes.push_back((x >> 16) & 255);
				}
			}
		std::fwrite(bytes.data(), 1, bytes.size(), f);
		written += bytes.size() / (float32 ? 8 : 6);
		r.store(b, std::memory_order_release);
		return true;
	}
};

/// How late a source is on the bar line: a cable takes a quantum (Core to the machine, by its clock; the machine to Core,
/// by its sound), and the master has its inserts and its ceiling after that. Cut on the bar line itself, a loop
/// began with 3 ms of what came before it.
static int lateBy(int64_t id) {
	Module* m = APP->engine->getModule(id);
	if (!m || !m->model) return 0;
	const int q = settings().quantum.load();
	return m->model->slug == "PushCore" ? 2 * q + core::masterInsert().late.load() : q;
}

Recorder::Recorder() {
	writer_ = std::thread([this] { run(); });
}
Recorder::~Recorder() {
	stopNow();
	quit_ = true;
	writer_.join();
}

static std::string clean(std::string s) {
	for (char& c : s)
		if (std::strchr("\\/:*?\"<>|", c) || uint8_t(c) < 32) c = '-';
	return s;
}

bool Recorder::start(const std::vector<Source>& sources, const Options& o) {
	if (state_ != IDLE || sources.empty()) return false;
	std::lock_guard<std::mutex> lock(mutex_);
	error_.clear();
	system::createDirectories(o.folder);
	std::string name = clean(o.name);
	if (name.empty()) {
		char t[32];
		std::time_t now = std::time(nullptr);
		std::strftime(t, sizeof(t), "%Y-%m-%d_%H-%M-%S", std::localtime(&now));
		name = t;
	}
	std::vector<std::shared_ptr<Track>> tr;
	std::vector<std::string> files;
	for (const Source& s : sources) {
		auto t = std::make_shared<Track>();
		t->id = s.moduleId;
		t->float32 = o.float32;
		t->late = o.onBar ? lateBy(s.moduleId) : 0;
		t->gain = 0.1f * std::pow(10.f, o.gainDb / 20.f);
		std::string base = system::join(o.folder, name + "_" + clean(s.name));
		t->path = base + ".wav";
		for (int k = 2; system::exists(t->path); k++) t->path = base + "_" + std::to_string(k) + ".wav";
		t->f = std::fopen(t->path.c_str(), "wb");
		if (!t->f) {
			error_ = "Cannot write " + t->path;
			for (auto& x : tr) std::fclose(x->f), system::remove(x->path);
			return false;
		}
		sampleRate_ = APP->engine->getSampleRate();
		if (o.loopSeam) t->seam = std::max(10u, uint32_t(std::lround(0.003 * sampleRate_)));
		t->header(sampleRate_);
		files.push_back(t->path);
		tr.push_back(t);
	}
	opt_ = o;
	Instrument::exportStems = o.mixStems;
	files_ = files;
	tracks_ = tr;
	fadeAt_ = -1, top_ = 0.f;
	clock_ = 0, from_ = -1, to_ = INT64_MAX, late_ = 0;
	for (auto& t : tr) late_ = std::max<int64_t>(late_, t->late);
	frames_ = 0, bars_ = 0, lost_ = 0, stopAsk_ = false, lastTick_ = -1, wasRunning_ = false;
	const bool runs = core::Registry::get().transport.running.load();
	opt_.onBar = o.onBar;
	state_ = o.onBar && runs ? WAIT_BAR : (o.onBar ? WAIT_BAR : RECORDING);
	live_.store(true, std::memory_order_release);
	return true;
}
void Recorder::stop() {
	if (state_ == WAIT_BAR || !opt_.onBar || !core::Registry::get().transport.running.load()) stopNow();
	else stopAsk_ = true;
}
void Recorder::stopNow() {
	if (state_ == RECORDING || state_ == WAIT_BAR) state_ = ENDING;
}
uint32_t Recorder::room() const {
	uint32_t n = Track::kSize;
	for (const auto& t : tracks_) n = std::min(n, Track::kSize - (t->w.load(std::memory_order_acquire) - t->r.load(std::memory_order_acquire)));
	return n;
}
void Recorder::fade(double seconds) {
	fadeLen_ = std::max<int64_t>(1, int64_t(seconds * sampleRate_));
	fadeAt_ = frames_.load();
}
void Recorder::follow(int64_t from, int64_t to) {
	for (auto& t : tracks_) if (t->id == from) t->id = to;
}
double Recorder::seconds() const { return double(frames_.load()) / std::max(sampleRate_, 1.f); }
std::string Recorder::error() {
	std::lock_guard<std::mutex> lock(mutex_);
	return error_;
}
std::vector<std::string> Recorder::files() {
	std::lock_guard<std::mutex> lock(mutex_);
	return files_;
}

void Recorder::quantum(int64_t frame, int n) {
	if (!live_.load(std::memory_order_acquire)) return;
	State st = state_.load(std::memory_order_relaxed);
	if (st != WAIT_BAR && st != RECORDING) return;
	// The bar lines, from Core's clock, at the sample: [from, to) of this quantum is written.
	const core::Transport& t = core::Registry::get().transport;
	qt::Now* now = qt::now();
	const int64_t at = clock_;
	clock_ += n;
	if (st == RECORDING && from_ < 0) from_ = at;
	for (int k = 0; k < n && to_ == INT64_MAX; k++) {
		if (now) now->offset = k;
		const bool runs = t.running.load();
		const int64_t tick = t.tick.load();
		const bool bar = runs && (tick != lastTick_ || !wasRunning_) && core::meter::isBarLine(tick);
		const bool first = lastTick_ == -1;
		lastTick_ = tick;
		wasRunning_ = runs;
		if (!bar) continue;
		if (st == WAIT_BAR) {
			if (first && tick > 0) continue;
			State was = WAIT_BAR;  // (or stopNow() meanwhile)
			if (!state_.compare_exchange_strong(was, RECORDING)) return;
			st = RECORDING, from_ = at + k;
		}
		else if (at + k > from_) {
			const int b = bars_.fetch_add(1) + 1;
			if (stopAsk_ || (opt_.bars > 0 && b >= opt_.bars)) {
				to_ = at + k;
				break;
			}
		}
	}
	if (st == WAIT_BAR) return;
	const int64_t fadeAt = fadeAt_.load(std::memory_order_relaxed);
	const float fadeStep = 1.f / float(fadeLen_.load(std::memory_order_relaxed));
	float top = top_.load(std::memory_order_relaxed);
	for (auto& tr : tracks_) {
		Module* m = APP->engine->getModule_NoLock(tr->id);
		Slot* s = m ? slotOf(m) : nullptr;
		auto* inst = opt_.mixStems ? dynamic_cast<Instrument*>(m) : nullptr;
		const uint32_t w = tr->w.load(std::memory_order_relaxed);
		const int64_t begin = from_ + tr->late, stop = to_ == INT64_MAX ? to_ : to_ + tr->late;
		const int from = int(std::max<int64_t>(0, begin - at)), to = int(std::min<int64_t>(n, stop - at));
		if (from >= to) continue;
		const uint32_t len = uint32_t(to - from);
		if (Track::kSize - (w - tr->r.load(std::memory_order_acquire)) < len) {
			lost_.fetch_add(len);
			continue;
		}
		for (int k = from; k < to; k++) {
			float* p = &tr->ring[size_t((w + uint32_t(k - from)) % Track::kSize) * 2];
			p[0] = s ? s->outL[k] : 0.f;
			p[1] = s ? (s->stereo ? s->outR[k] : s->outL[k]) : 0.f;
			if (inst) {
				const auto& g = inst->exportGain[(frame + k) & 63];
				if (g.frame == frame + k) p[0] *= g.l, p[1] *= g.r;
			}
			if (fadeAt >= 0) {
				const float g = math::clamp(1.f - float(at + k - begin - fadeAt) * fadeStep, 0.f, 1.f);
				p[0] *= g * g, p[1] *= g * g;
			}
			top = std::max(top, std::max(std::fabs(p[0]), std::fabs(p[1])));
		}
		tr->w.store(w + len, std::memory_order_release);
	}
	top_.store(top, std::memory_order_relaxed);
	frames_ = std::max<int64_t>(0, std::min(clock_ - late_, to_) - from_);
	if (to_ != INT64_MAX && clock_ >= to_ + late_) state_ = ENDING;
}

void Recorder::run() {
	while (!quit_ || live_) {
		std::this_thread::sleep_for(std::chrono::milliseconds(40));
		if (!live_) continue;
		const bool end = state_ == ENDING;
		if (end) std::this_thread::sleep_for(std::chrono::milliseconds(20));  // the quantum in progress is over
		std::lock_guard<std::mutex> lock(mutex_);
		for (auto& t : tracks_) t->drain(end);
		if (!end) continue;
		live_ = false;
		Instrument::exportStems = false;
		const bool empty = frames_ == 0;
		uint64_t longest = 0;  // stopped at once: the least late has a few samples more
		for (auto& t : tracks_) longest = std::max(longest, t->written);
		for (auto& t : tracks_) {
			const std::vector<uint8_t> rest(size_t(longest - t->written) * (t->float32 ? 8 : 6), 0);
			if (!rest.empty() && !lost_) std::fwrite(rest.data(), 1, rest.size(), t->f), t->written = longest;
			t->header(sampleRate_);
			std::fclose(t->f);
			if (empty) system::remove(t->path);
		}
		if (empty) files_.clear();
		state_ = IDLE;
	}
}

}  // namespace appeng
