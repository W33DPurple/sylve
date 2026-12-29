#pragma once
// (1.6) IMAGE, ATELIER's page where a picture becomes a sound (ImageSound.hpp says how, ImageGen.hpp draws them).
// The picture is drawn with the mouse, read from a file or drawn by GEN. What comes out is what BLEND gives: heard at
// once, a wavetable in USER 1-8, ATELIER's whole sound, a WAV.
//
// Threads: the picture and its Undo under `ink`, held for a copy at most (the hand that draws never waits for a
// render); its settings are atomics, written from any thread; the worker makes the sound (Atelier::imageService);
// play() is the audio thread's. What is heard goes there by a pointer and comes back the same way to be freed.
#include "ImageGen.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace atelier {

enum ImageKnob { IK_READ, IK_LENGTH, IK_CONTRAST, IK_FLOOR, IK_EDGES, IK_TOP, IK_KEY, IK_WIDTH, kImageKnobs };
constexpr const char* kImageNames[kImageKnobs] = {"Reading", "Lasts", "Contrast", "Floor", "Outline", "Highest", "In key", "Sides"};
constexpr const char* kImageLengths[] = {"1/4 s", "1/2 s", "1 s", "2 s", "4 s", "8 s", "1/4 bar", "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars"};
constexpr int kImageLens = 12, kImageBars = 6;  // from there, bars
constexpr float kImageDef[kImageKnobs] = {1.f, 8.f, 0.6f, 0.1f, 0.f, 0.75f, 0.f, 1.f};
constexpr float kImageMax[kImageKnobs] = {1.f, kImageLens - 1.f, 1.f, 0.9f, 1.f, 1.f, 1.f, 1.f};
constexpr bool imageStepped(int k) { return k == IK_READ || k == IK_LENGTH || k == IK_KEY; }
enum ImageOp : uint8_t { IO_GEN, IO_MUTATE, IO_UNDO, IO_REDO, IO_CLEAR, IO_TABLE, IO_SOUND, IO_WAV, IO_NEGATIVE };

inline float imageSeconds(int length, float bar) {
	static const float kSeconds[kImageBars] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f}, kBars[kImageLens - kImageBars] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f};
	length = length < 0 ? 0 : length >= kImageLens ? kImageLens - 1 : length;
	return std::min(32.f, length < kImageBars ? kSeconds[length] : kBars[length - kImageBars] * bar);
}
inline void imageText(int k, float x, bool scan, char* out, size_t n) {
	switch (k) {
		case IK_READ: std::snprintf(out, n, "%s", x > 0.5f ? "SCAN" : "TABLE"); break;
		case IK_LENGTH: std::snprintf(out, n, "%s", kImageLengths[std::max(0, std::min(kImageLens - 1, static_cast<int>(std::lround(x))))]); break;
		case IK_TOP:
			if (scan) std::snprintf(out, n, "%.1f kHz", imagesound::topHz(x) * 0.001);
			else std::snprintf(out, n, "%d harm", imagesound::topHarmonic(x));
			break;
		case IK_KEY: std::snprintf(out, n, "%s", x > 0.5f ? "ON" : "OFF"); break;
		default: std::snprintf(out, n, "%d %%", static_cast<int>(std::lround(x * 100.f))); break;
	}
}

struct Imager {
	using Picture = imagesound::Picture;
	struct Raw { int w = 0, h = 0; std::vector<uint8_t> rgba; };  // the first row = the top

	// --- the picture, under `ink`
	mutable std::mutex ink;
	Picture pic;
	/// What Undo brings back; a photograph with the settings chosen for it.
	struct Shot { Picture pic; bool photo = false; float floor = 0.f, edges = 0.f; };
	std::vector<Shot> undo, redo;
	bool photo = false;                          // it came from a file, and its settings were chosen
	std::array<int, 4> drawn{{-1, -1, -1, -1}};  // the kinds GEN drew last
	std::string wanted;                          // a file to read
	std::atomic<uint32_t> serial{1};             // one more each time the picture is not the same
	static constexpr size_t kUndos = 24;

	// --- its settings, from any thread
	std::atomic<float> knob[kImageKnobs];
	std::atomic<uint32_t> asked{1};     // one more at each change
	std::atomic<uint32_t> made{0};      // the one the result is of (the worker's)
	std::atomic<bool> hearNext{false};  // once it is made
	std::atomic<bool> up{false};        // the page is shown, on the Push or on the panel
	std::atomic<bool> view{false};      // on the panel, by its button
	std::atomic<bool> loop{false}, busy{false}, blank{true};
	std::atomic<bool> silent{true};     // what was made last says nothing
	std::atomic<float> barSeconds{2.f};
	std::atomic<int> scale{0xFFF};      // the notes of the rack's scale, bit n = n semitones over C
	std::atomic<float> at{-1.f};        // where it is read, 0..1; under 0: silent
	std::atomic<bool> playing{false};

	// --- the worker's
	std::shared_ptr<const imagesound::Result> result;
	std::atomic<int> gives{-1};         // what was asked of it (IO_TABLE, IO_SOUND, IO_WAV), given once it is made
	int slot = 0;
	uint32_t seen = 0;
	float barMade = 0.f, rateMade = 0.f;
	int scaleMade = -1;
	std::chrono::steady_clock::time_point still, worked;  // the last gesture seen, the end of the last render
	/// The pixels of a PNG or a JPG (the module's: luciole/Pictures.hpp).
	std::function<bool(const std::string&, Raw&, std::string&)> read;

	Imager() { for (int k = 0; k < kImageKnobs; k++) knob[k] = kImageDef[k]; }
	~Imager() {
		delete coming_.exchange(nullptr);
		delete gone_.exchange(nullptr);
		delete live_;
	}
	void changed(bool hear) {
		if (hear) hearNext = true;
		asked.fetch_add(1);
	}
	bool scan() const { return knob[IK_READ].load() > 0.5f; }
	int lastKind() const { return drawn[0] < 0 ? 0 : drawn[0]; }
	void set(int k, float x, bool hear = true) {
		if (k < 0 || k >= kImageKnobs || !std::isfinite(x)) return;
		x = std::max(0.f, std::min(kImageMax[k], imageStepped(k) ? std::round(x) : x));
		if (knob[k].exchange(x) != x) changed(hear);
	}
	imagesound::Settings settings(float rate) const {
		imagesound::Settings s;
		s.scan = scan(), s.seconds = imageSeconds(static_cast<int>(knob[IK_LENGTH].load()), barSeconds.load());
		s.contrast = knob[IK_CONTRAST].load(), s.floor = knob[IK_FLOOR].load(), s.edges = knob[IK_EDGES].load(), s.top = knob[IK_TOP].load();
		s.scale = knob[IK_KEY].load() > 0.5f ? static_cast<uint16_t>(scale.load()) : 0, s.width = knob[IK_WIDTH].load(), s.rate = rate;
		return s;
	}

	// --- gestures on the picture: the UI thread's, or the worker's for the Push. Never the audio thread's.
	/// `ink` held, these three.
	Shot shot() const { return {pic, photo, knob[IK_FLOOR].load(), knob[IK_EDGES].load()}; }
	void keep() {  // before a gesture
		if (undo.size() >= kUndos) undo.erase(undo.begin());
		undo.push_back(shot()), redo.clear();
	}
	void touched() { serial.fetch_add(1), blank = pic.empty(); }
	void gen(uint32_t seed) {
		{
			std::lock_guard<std::mutex> lock(ink);
			keep();
			imagesound::gen(pic, seed, scan(), knob[IK_TOP].load(), drawn);
			if (photo) photo = false, knob[IK_EDGES] = kImageDef[IK_EDGES], knob[IK_FLOOR] = kImageDef[IK_FLOOR];
			touched();
		}
		changed(true);
	}
	void mutate(uint32_t seed) {
		if (blank) return gen(seed);
		{
			std::lock_guard<std::mutex> lock(ink);
			keep();
			imagesound::mutate(pic, seed, scan(), knob[IK_TOP].load());
			touched();
		}
		changed(true);
	}
	/// Dark and light exchanged.
	void negative() {
		{
			std::lock_guard<std::mutex> lock(ink);
			keep();
			for (uint8_t& v : pic.light) v = static_cast<uint8_t>(252 - v);
			touched();
		}
		changed(true);
	}
	bool back(bool again) {
		{
			std::lock_guard<std::mutex> lock(ink);
			std::vector<Shot> &from = again ? redo : undo, &to = again ? undo : redo;
			if (from.empty()) return false;
			to.push_back(shot());
			Shot& s = from.back();
			if (s.photo != photo) knob[IK_FLOOR] = s.floor, knob[IK_EDGES] = s.edges;
			photo = s.photo, pic = std::move(s.pic), from.pop_back();
			touched();
		}
		changed(true);
		return true;
	}
	void clear() {
		{
			std::lock_guard<std::mutex> lock(ink);
			if (pic.empty()) return;
			keep(), pic = Picture(), touched();
		}
		stop(), changed(false);
	}
	/// A stroke of the brush from a point to the next, x in columns, y in rows from the lowest; `level` 0: the eraser.
	void stroke(float x0, float y0, float x1, float y1, float size, float level, float place, bool first) {
		std::lock_guard<std::mutex> lock(ink);
		if (first) keep();
		const float dx = x1 - x0, dy = y1 - y0, len = dx * dx + dy * dy, reach = size + 1.f;
		const int ax = std::max(0, static_cast<int>(std::floor(std::min(x0, x1) - reach))), bx = std::min(imagesound::kW - 1, static_cast<int>(std::ceil(std::max(x0, x1) + reach)));
		const int ay = std::max(0, static_cast<int>(std::floor(std::min(y0, y1) - reach))), by = std::min(imagesound::kH - 1, static_cast<int>(std::ceil(std::max(y0, y1) + reach)));
		for (int y = ay; y <= by; y++)
			for (int x = ax; x <= bx; x++) {
				const float px = static_cast<float>(x) - x0, py = static_cast<float>(y) - y0, u = len > 0.f ? std::max(0.f, std::min(1.f, (px * dx + py * dy) / len)) : 0.f;
				const float ex = px - u * dx, ey = py - u * dy, k = std::max(0.f, std::min(1.f, size + 0.5f - std::sqrt(ex * ex + ey * ey)));  // a soft edge
				if (k <= 0.f) continue;
				const float was = pic.lightAt(x, y), side = pic.sideAt(x, y);
				if (level <= 0.f) pic.put(x, y, was * (1.f - k), side);
				else if (k * level >= was || k > 0.9f) pic.put(x, y, k > 0.9f ? level : k * level, place);
			}
		touched();
	}
	void open(const std::string& path) {
		{
			std::lock_guard<std::mutex> lock(ink);
			wanted = path;
		}
		hearNext = true, view = true;
	}
	static bool pictureFile(const std::string& path) {
		const size_t dot = path.find_last_of('.');
		std::string e = dot == std::string::npos ? "" : path.substr(dot + 1);
		for (char& c : e) c = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c;
		return e == "png" || e == "jpg" || e == "jpeg";
	}
	/// The pixels of a file made the picture (the worker's), so that it is a sound: a drawing on white paper in negative,
	/// a full picture (a photograph) by its outlines, the dim ones left out.
	void place(const Raw& r) {
		Picture n;
		double sum = 0.0, rim = 0.0;
		int rims = 0;
		for (int y = 0; y < imagesound::kH; y++) {
			const int v = imagesound::kH - 1 - y, y0 = v * r.h / imagesound::kH, y1 = std::max(y0 + 1, (v + 1) * r.h / imagesound::kH);
			for (int x = 0; x < imagesound::kW; x++) {
				const int x0 = x * r.w / imagesound::kW, x1 = std::max(x0 + 1, (x + 1) * r.w / imagesound::kW);
				float c[3] = {}, most = 0.f;
				for (int q = y0; q < y1 && q < r.h; q++)
					for (int p = x0; p < x1 && p < r.w; p++) {
						const uint8_t* z = &r.rgba[4 * (static_cast<size_t>(q) * static_cast<size_t>(r.w) + static_cast<size_t>(p))];
						for (int i = 0; i < 3; i++) c[i] += static_cast<float>(z[i]);
						most += 255.f;
					}
				for (float& i : c) i /= std::max(1.f, most);
				const float l = 0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2], high = std::max(c[0], std::max(c[1], c[2]));
				n.put(x, y, l, high > 0.02f ? (c[2] - c[0]) / high : 0.f);
				sum += l;
				if (x < 4 || y < 2 || x >= imagesound::kW - 4 || y >= imagesound::kH - 2) rim += l, rims++;
			}
		}
		imagesound::Settings s = settings(48000.f);
		s.contrast = kImageDef[IK_CONTRAST], s.floor = kImageDef[IK_FLOOR], s.edges = 0.f;
		if (sum / imagesound::kPixels > 0.55 && rim / std::max(1, rims) > 0.6)
			for (uint8_t& v : n.light) v = static_cast<uint8_t>(252 - v);
		if (imagesound::filled(imagesound::levels(n, s, false)) > 0.25f) {
			s.edges = 1.f;
			while (s.floor < 0.59f && imagesound::filled(imagesound::levels(n, s, false)) > 0.18f) s.floor += 0.05f;
		}
		{
			std::lock_guard<std::mutex> lock(ink);
			keep(), pic = std::move(n), photo = true;
			knob[IK_CONTRAST] = s.contrast, knob[IK_FLOOR] = s.floor, knob[IK_EDGES] = s.edges;
			touched();
		}
		changed(true);
	}

	// --- kept in a session: each row as what it differs from the point at its left, the runs counted
	static std::vector<uint8_t> pack(const uint8_t* x) {
		std::vector<uint8_t> d(imagesound::kPixels), out;
		for (int i = 0; i < imagesound::kPixels; i++) d[static_cast<size_t>(i)] = static_cast<uint8_t>(x[i] - (i % imagesound::kW ? x[i - 1] : 0));
		for (size_t i = 0; i < d.size();) {  // n < 128: n + 1 bytes as they are; else one byte, n - 125 times
			size_t run = 1;
			while (i + run < d.size() && run < 130 && d[i + run] == d[i]) run++;
			if (run >= 3) { out.push_back(static_cast<uint8_t>(run + 125)), out.push_back(d[i]), i += run; continue; }
			size_t n = 0;
			while (i + n < d.size() && n < 128 && !(i + n + 2 < d.size() && d[i + n] == d[i + n + 1] && d[i + n] == d[i + n + 2])) n++;
			out.push_back(static_cast<uint8_t>(n - 1)), out.insert(out.end(), d.begin() + static_cast<std::ptrdiff_t>(i), d.begin() + static_cast<std::ptrdiff_t>(i + n)), i += n;
		}
		return out;
	}
	static bool unpack(const std::vector<uint8_t>& in, uint8_t* x) {
		size_t at = 0;
		for (size_t i = 0; i < in.size();) {
			const size_t n = in[i] < 128 ? in[i] + 1u : in[i] - 125u;
			const bool run = in[i++] >= 128;
			if (at + n > static_cast<size_t>(imagesound::kPixels) || i + (run ? 1u : n) > in.size()) return false;
			for (size_t k = 0; k < n; k++) x[at++] = in[run ? i : i + k];
			i += run ? 1u : n;
		}
		if (at != static_cast<size_t>(imagesound::kPixels)) return false;
		for (int i = 0; i < imagesound::kPixels; i++) if (i % imagesound::kW) x[i] = static_cast<uint8_t>(x[i] + x[i - 1]);
		return true;
	}
	/// The two planes, packed; `side` empty: all in the middle.
	void save(std::vector<uint8_t>& light, std::vector<uint8_t>& side) const {
		std::lock_guard<std::mutex> lock(ink);
		light = pack(pic.light.data()), side.clear();
		if (std::any_of(pic.side.begin(), pic.side.end(), [](int8_t v) { return v != 0; })) side = pack(reinterpret_cast<const uint8_t*>(pic.side.data()));
	}
	/// Nothing (an old session): the page as new. Its settings are there already; nothing is heard.
	void restore(const std::vector<uint8_t>& light, const std::vector<uint8_t>& side) {
		Picture n;
		if (!light.empty() && !unpack(light, n.light.data())) n = Picture();
		if (!side.empty() && !unpack(side, reinterpret_cast<uint8_t*>(n.side.data()))) n.side.assign(imagesound::kPixels, 0);
		{
			std::lock_guard<std::mutex> lock(ink);
			pic = std::move(n), undo.clear(), redo.clear(), wanted.clear(), drawn.fill(-1), photo = knob[IK_EDGES].load() > 0.f, touched();
		}
		stop(), changed(false), hearNext = false;
	}
	bool plain() const {
		for (int k = 0; k < kImageKnobs; k++) if (knob[k].load() != kImageDef[k]) return false;
		return blank;
	}

	// --- what the panel shows (the UI thread's): what is heard, over the picture, faint
	void look(std::vector<uint8_t>& rgba) const {
		Picture p;
		{
			std::lock_guard<std::mutex> lock(ink);
			p = pic;
		}
		const std::vector<float> v = p.empty() ? std::vector<float>(static_cast<size_t>(imagesound::kPixels), 0.f) : imagesound::levels(p, settings(48000.f), false);
		static const float kSide[2][3] = {{1.f, 0.55f, 0.2f}, {0.2f, 0.72f, 1.f}}, kMiddle[3] = {1.f, 0.96f, 0.88f}, kGround[3] = {0.05f, 0.04f, 0.06f};
		rgba.resize(4 * static_cast<size_t>(imagesound::kPixels));
		for (int y = 0; y < imagesound::kH; y++)
			for (int x = 0; x < imagesound::kW; x++) {
				const float s = p.sideAt(x, y), a = std::max(0.22f * p.lightAt(x, y), std::pow(v[static_cast<size_t>(y) * imagesound::kW + static_cast<size_t>(x)], 0.6f));
				uint8_t* q = &rgba[4 * (static_cast<size_t>(imagesound::kH - 1 - y) * imagesound::kW + static_cast<size_t>(x))];
				for (int i = 0; i < 3; i++) q[i] = static_cast<uint8_t>(255.f * std::min(1.f, kGround[i] + a * (kMiddle[i] + std::fabs(s) * (kSide[s > 0.f][i] - kMiddle[i]))));
				q[3] = 255;
			}
	}

	// --- hearing it. From any thread:
	void hear() {
		if (made.load() != asked.load() || busy.load()) hearNext = true;
		else if (!silent.load()) ask_ = 1;
	}
	void stop() { ask_ = 2; }
	/// The button HEAR: from the beginning, or silence.
	void press() { playing.load() ? stop() : hear(); }
	/// The worker's: what is made goes to the audio thread.
	void hand(const core::blend::Sound& s, bool hear) {
		Heard* h = new Heard;
		h->l = s.l, h->r = s.r, h->hear = hear;
		for (float& v : h->l) v *= 10.f;
		for (float& v : h->r) v *= 10.f;
		delete coming_.exchange(h);
	}
	void sweep() { delete gone_.exchange(nullptr); }
	/// The audio thread's.
	void play(float& l, float& r) {
		if (coming_.load(std::memory_order_relaxed) && !gone_.load(std::memory_order_acquire))
			if (Heard* h = coming_.exchange(nullptr, std::memory_order_acq_rel)) {
				size_t to = SIZE_MAX;
				if (at_ != SIZE_MAX) {  // it turns: the new one goes on from the same place
					offL_ += lastL_, offR_ += lastR_, fade_ = 0;
					if (loop.load(std::memory_order_relaxed) && live_ && !live_->l.empty()) to = static_cast<size_t>(static_cast<double>(at_) / static_cast<double>(live_->l.size()) * static_cast<double>(h->l.size()));
				}
				gone_.store(live_, std::memory_order_release);
				live_ = h, at_ = to;
				if (to == SIZE_MAX && h->hear) start();
			}
		if (ask_.load(std::memory_order_relaxed)) {
			const int a = ask_.exchange(0);
			if (at_ != SIZE_MAX) offL_ += lastL_, offR_ += lastR_;
			at_ = SIZE_MAX;
			if (a == 1 && live_) start();
		}
		lastL_ = lastR_ = 0.f;
		if (at_ != SIZE_MAX && at_ >= live_->l.size()) at_ = loop.load(std::memory_order_relaxed) && !live_->l.empty() ? 0 : SIZE_MAX;
		if (at_ != SIZE_MAX) {
			const float g = fade_ < kFade ? static_cast<float>(fade_++) / kFade : 1.f;  // it may begin in the middle
			lastL_ = g * live_->l[at_], lastR_ = g * live_->r[at_], at_++;
		}
		if (++tell_ >= 256) {
			tell_ = 0;
			at.store(at_ == SIZE_MAX ? -1.f : static_cast<float>(at_) / static_cast<float>(live_->l.size()), std::memory_order_relaxed);
			playing.store(at_ != SIZE_MAX, std::memory_order_relaxed);
		}
		offL_ = std::fabs(offL_) < 1e-4f ? 0.f : offL_ * 0.98f, offR_ = std::fabs(offR_) < 1e-4f ? 0.f : offR_ * 0.98f;
		l += lastL_ + offL_, r += lastR_ + offR_;
	}

private:
	struct Heard { std::vector<float> l, r; bool hear = false; };
	static constexpr int kFade = 144;
	void start() { at_ = 0, fade_ = 0; }
	std::atomic<Heard*> coming_{nullptr}, gone_{nullptr};
	std::atomic<int> ask_{0};  // 1: from its beginning, 2: silence
	Heard* live_ = nullptr;
	size_t at_ = SIZE_MAX;
	int tell_ = 0, fade_ = 0;
	float lastL_ = 0.f, lastR_ = 0.f, offL_ = 0.f, offR_ = 0.f;
};

}  // namespace atelier
