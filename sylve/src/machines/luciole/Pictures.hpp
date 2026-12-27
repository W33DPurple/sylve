#pragma once
// LUCIOLE's pictures (lot 12): the PNG and JPG files dropped on the panel. A
// thread of its own reads, decodes, turns (EXIF) and shrinks them, and finds
// their colours; the thread that draws takes the ones that are ready
// (Render.hpp makes the textures). Pure C++17, no Rack, no OpenGL.
//
// The decoder is stb_image, compiled once already by nanovg (inside Sylve, and
// exported by Rack): only declared here.
//
// The audio thread sees a Shelf only: how many there are, their colour (atomics).
#include "Params.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

extern "C" {
unsigned char* stbi_load_from_memory(unsigned char const* buffer, int len, int* x, int* y, int* comp, int req_comp);
int stbi_info_from_memory(unsigned char const* buffer, int len, int* x, int* y, int* comp);
void stbi_image_free(void* retval_from_stbi_load);
}

namespace luciole {

/// What the pads and the clock need to know of the pictures.
struct Shelf {
	std::atomic<int> count{0};
	std::atomic<uint32_t> rgb[kPictures] = {};  // the colour of each (0: not read)
};

struct Picture {
	int w = 0, h = 0;
	std::vector<uint8_t> rgba;  // the first row = the top; A: its light, blurred (a relief)
	float pal[3][3] = {};       // colour(t) = pal[0] + pal[1] * cos(2 pi (t + pal[2])): Visual.hpp's Pal, its c = 1
	uint32_t rgb = 0;           // its most telling colour
	uint32_t serial = 0;        // never the same twice
	std::string path;
	std::filesystem::file_time_type when;  // a file changed is read again
};
using PicturePtr = std::shared_ptr<const Picture>;

namespace pictures {

constexpr uintmax_t kMaxFile = 96u << 20;
constexpr int kMaxSide = 16384;
constexpr double kMaxPixels = 80e6;

inline std::string nameOf(const std::string& path) {
	const size_t s = path.find_last_of("/\\");
	return s == std::string::npos ? path : path.substr(s + 1);
}
inline bool pictureFile(const std::string& path) {
	const size_t dot = path.find_last_of('.');
	if (dot == std::string::npos)
		return false;
	std::string e = path.substr(dot + 1);
	for (char& c : e)
		c = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c;
	return e == "png" || e == "jpg" || e == "jpeg";
}
inline uint32_t newSerial() {
	static std::atomic<uint32_t> n{0};
	return ++n;
}

/// How a phone held the camera (EXIF, 1..8; 1 = upright).
inline int orientation(const std::vector<uint8_t>& f) {
	if (f.size() < 16 || f[0] != 0xFF || f[1] != 0xD8)
		return 1;
	size_t i = 2;
	while (i + 4 <= f.size() && f[i] == 0xFF && f[i + 1] != 0xDA) {
		const size_t len = static_cast<size_t>(f[i + 2]) << 8 | f[i + 3], at = i + 4, end = i + 2 + len;
		if (len < 2 || end > f.size())
			return 1;
		if (f[i + 1] == 0xE1 && len >= 16 && !std::memcmp(&f[at], "Exif\0\0", 6)) {
			const size_t t = at + 6;
			const bool le = f[t] == 'I';
			auto u16 = [&](size_t p) { return p + 2 > end ? 0u : le ? f[p] | static_cast<unsigned>(f[p + 1]) << 8 : f[p + 1] | static_cast<unsigned>(f[p]) << 8; };
			auto u32 = [&](size_t p) { return le ? u16(p) | u16(p + 2) << 16 : u16(p + 2) | u16(p) << 16; };
			const size_t dir = t + u32(t + 4);
			if (dir >= end)
				return 1;
			const unsigned n = u16(dir);
			for (unsigned k = 0; k < n && dir + 2 + 12 * (k + 1) <= end; k++)
				if (u16(dir + 2 + 12 * k) == 0x0112) {
					const unsigned v = u16(dir + 2 + 12 * k + 8);
					return v >= 1 && v <= 8 ? static_cast<int>(v) : 1;
				}
			return 1;
		}
		i = end;
	}
	return 1;
}

/// The light of every pixel, blurred (three boxes), into A.
inline void relief(Picture& p) {
	const int w = p.w, h = p.h, r = std::max(1, std::max(w, h) / 160);
	std::vector<float> a(static_cast<size_t>(w) * h), b(a.size());
	for (size_t i = 0; i < a.size(); i++)
		a[i] = 0.3f * p.rgba[4 * i] + 0.59f * p.rgba[4 * i + 1] + 0.11f * p.rgba[4 * i + 2];
	auto run = [r](const float* from, float* to, int n, int step) {
		const float k = 1.f / static_cast<float>(2 * r + 1);
		auto at = [&](int i) { return from[static_cast<ptrdiff_t>(i < 0 ? 0 : (i >= n ? n - 1 : i)) * step]; };
		float s = 0.f;
		for (int i = -r; i <= r; i++)
			s += at(i);
		for (int i = 0; i < n; i++) {
			to[static_cast<ptrdiff_t>(i) * step] = s * k;
			s += at(i + r + 1) - at(i - r);
		}
	};
	for (int pass = 0; pass < 3; pass++) {
		for (int y = 0; y < h; y++)
			run(&a[static_cast<size_t>(y) * w], &b[static_cast<size_t>(y) * w], w, 1);
		for (int x = 0; x < w; x++)
			run(&b[x], &a[x], h, w);
	}
	for (size_t i = 0; i < a.size(); i++)
		p.rgba[4 * i + 3] = static_cast<uint8_t>(std::min(255.f, std::max(0.f, a[i] + 0.5f)));
}

/// Its colours: five groups of pixels (k-means, the vivid ones count more), set in
/// a ring from the dark to the light and back, and the cosines nearest to that ring.
inline void colours(Picture& p) {
	constexpr int K = 5;
	struct Px { float c[3], w; };
	std::vector<Px> px;
	const int sx = std::max(1, p.w / 64), sy = std::max(1, p.h / 64);
	for (int y = sy / 2; y < p.h; y += sy)
		for (int x = sx / 2; x < p.w; x += sx) {
			const uint8_t* q = &p.rgba[4 * (static_cast<size_t>(y) * p.w + x)];
			Px v{{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f}, 1.f};
			const float mx = std::max(v.c[0], std::max(v.c[1], v.c[2])), mn = std::min(v.c[0], std::min(v.c[1], v.c[2]));
			v.w = 0.15f + (mx - mn) + 0.2f * mx;
			px.push_back(v);
		}
	auto light = [](const float* c) { return 0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2]; };
	std::sort(px.begin(), px.end(), [&](const Px& a, const Px& b) { return light(a.c) < light(b.c); });
	float c[K][3], mass[K] = {};
	for (int k = 0; k < K; k++)
		for (int i = 0; i < 3; i++)
			c[k][i] = px[(px.size() - 1) * static_cast<size_t>(2 * k + 1) / (2 * K)].c[i];
	for (int turn = 0; turn < 12; turn++) {
		float s[K][3] = {}, m[K] = {};
		for (const Px& v : px) {
			int best = 0;
			float bd = 1e9f;
			for (int k = 0; k < K; k++) {
				float d = 0.f;
				for (int i = 0; i < 3; i++)
					d += (v.c[i] - c[k][i]) * (v.c[i] - c[k][i]);
				if (d < bd) {
					bd = d;
					best = k;
				}
			}
			m[best] += v.w;
			for (int i = 0; i < 3; i++)
				s[best][i] += v.w * v.c[i];
		}
		for (int k = 0; k < K; k++) {
			mass[k] = m[k];
			if (m[k] > 0.f)
				for (int i = 0; i < 3; i++)
					c[k][i] = s[k][i] / m[k];
		}
	}
	int order[K] = {0, 1, 2, 3, 4};
	std::sort(order, order + K, [&](int a, int b) { return light(c[a]) < light(c[b]); });
	static const int ring[K] = {0, 2, 4, 3, 1};  // up one side, down the other
	float top = 0.f;
	for (int i = 0; i < 3; i++) {
		float a = 0.f, re = 0.f, im = 0.f;
		for (int j = 0; j < K; j++) {
			const float v = c[order[ring[j]]][i], w = 6.2831853f * static_cast<float>(j) / K;
			a += v / K;
			re += v * std::cos(w) * 2.f / K;
			im += v * std::sin(w) * 2.f / K;
		}
		p.pal[0][i] = a;
		p.pal[1][i] = std::sqrt(re * re + im * im);
		p.pal[2][i] = std::atan2(-im, re) / 6.2831853f;
		top = std::max(top, a + p.pal[1][i]);
	}
	const float up = top > 0.05f ? std::min(4.f, 0.92f / top) : 1.f;  // a dark picture still gives light
	for (int i = 0; i < 3; i++) {
		p.pal[0][i] *= up;
		p.pal[1][i] *= up;
	}
	float best = -1.f;
	for (int k = 0; k < K; k++) {
		const float mx = std::max(c[k][0], std::max(c[k][1], c[k][2])), mn = std::min(c[k][0], std::min(c[k][1], c[k][2]));
		const float score = std::sqrt(mass[k]) * (0.05f + mx - mn);
		if (score > best) {
			best = score;
			const float g = 255.f / std::max(0.2f, mx);
			p.rgb = 0;
			for (int i = 0; i < 3; i++)
				p.rgb = p.rgb << 8 | static_cast<uint32_t>(std::min(255.f, c[k][i] * g));
		}
	}
	p.rgb |= 0x010101;  // never "not read"
}

/// The pixels of a file, no side over `side`, upright. nullptr: `why` says it.
inline std::shared_ptr<Picture> read(const std::string& path, int side, const std::atomic<bool>& stop, std::string& why) {
	namespace fs = std::filesystem;
	try {
		const fs::path at = fs::u8path(path);
		std::error_code ec;
		const uintmax_t size = fs::file_size(at, ec);
		if (ec) {
			why = "file not found";
			return nullptr;
		}
		if (size < 16 || size > kMaxFile) {
			why = size < 16 ? "empty file" : "file over 96 MB";
			return nullptr;
		}
		std::vector<uint8_t> f(static_cast<size_t>(size));
		std::ifstream in(at, std::ios::binary);
		if (!in.read(reinterpret_cast<char*>(f.data()), static_cast<std::streamsize>(size))) {
			why = "cannot be read";
			return nullptr;
		}
		in.close();
		int w = 0, h = 0, n = 0;
		if (!stbi_info_from_memory(f.data(), static_cast<int>(size), &w, &h, &n) || w < 1 || h < 1) {
			why = f[0] == 0x89 && size > 24 && f[24] == 16 ? "a PNG of 16 bits a colour: save it in 8" : "not a PNG or a JPG it can read";
			return nullptr;
		}
		if (w > kMaxSide || h > kMaxSide || static_cast<double>(w) * h > kMaxPixels) {
			why = "too large (80 million pixels at most)";
			return nullptr;
		}
		if (stop.load(std::memory_order_relaxed))
			return nullptr;
		std::unique_ptr<unsigned char, void (*)(void*)> px(stbi_load_from_memory(f.data(), static_cast<int>(size), &w, &h, &n, 4), stbi_image_free);
		if (!px) {
			why = "damaged";
			return nullptr;
		}
		// Shrunk by areas, laid over black.
		const float k = std::min(1.f, static_cast<float>(side) / static_cast<float>(std::max(w, h)));
		const int sw = std::max(1, static_cast<int>(w * k + 0.5f)), sh = std::max(1, static_cast<int>(h * k + 0.5f));
		std::vector<uint8_t> small(static_cast<size_t>(sw) * sh * 3);
		for (int y = 0; y < sh; y++) {
			const int y0 = static_cast<int>(static_cast<int64_t>(y) * h / sh), y1 = std::max(y0 + 1, static_cast<int>(static_cast<int64_t>(y + 1) * h / sh));
			for (int x = 0; x < sw; x++) {
				const int x0 = static_cast<int>(static_cast<int64_t>(x) * w / sw), x1 = std::max(x0 + 1, static_cast<int>(static_cast<int64_t>(x + 1) * w / sw));
				uint32_t s[3] = {};
				for (int v = y0; v < y1; v++) {
					const unsigned char* q = px.get() + 4 * (static_cast<size_t>(v) * w + x0);
					for (int u = x0; u < x1; u++, q += 4)
						for (int i = 0; i < 3; i++)
							s[i] += static_cast<uint32_t>(q[i]) * q[3] / 255u;
				}
				const uint32_t count = static_cast<uint32_t>((y1 - y0) * (x1 - x0));
				for (int i = 0; i < 3; i++)
					small[3 * (static_cast<size_t>(y) * sw + x) + i] = static_cast<uint8_t>(s[i] / count);
			}
		}
		px.reset();
		if (stop.load(std::memory_order_relaxed))
			return nullptr;
		const int o = orientation(f);
		auto p = std::make_shared<Picture>();
		p->w = o >= 5 ? sh : sw;
		p->h = o >= 5 ? sw : sh;
		p->rgba.resize(static_cast<size_t>(p->w) * p->h * 4);
		for (int y = 0; y < p->h; y++)
			for (int x = 0; x < p->w; x++) {
				int u = o >= 5 ? y : x, v = o >= 5 ? x : y;
				if (o == 2 || o == 3 || o == 7 || o == 8)
					u = sw - 1 - u;
				if (o == 3 || o == 4 || o == 6 || o == 7)
					v = sh - 1 - v;
				std::memcpy(&p->rgba[4 * (static_cast<size_t>(y) * p->w + x)], &small[3 * (static_cast<size_t>(v) * sw + u)], 3);
			}
		relief(*p);
		colours(*p);
		p->path = path;
		p->when = fs::last_write_time(at, ec);
		p->serial = newSerial();
		return p;
	}
	catch (...) {  // no memory left for it, a name the system refuses
		why = "cannot be read";
		return nullptr;
	}
}

/// The one shown while there is none: a moon over the forest, its fireflies.
inline PicturePtr own() {
	static const PicturePtr one = [] {
		auto p = std::make_shared<Picture>();
		p->w = 800;
		p->h = 450;
		p->rgba.resize(static_cast<size_t>(p->w) * p->h * 4);
		auto clamp = [](float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); };
		auto hash = [](int n) {
			uint32_t x = static_cast<uint32_t>(n) * 2654435761u;
			x ^= x >> 15;
			x *= 2246822519u;
			x ^= x >> 13;
			return static_cast<float>(x & 0xFFFFFF) / 16777216.f;
		};
		std::vector<float> ridge(static_cast<size_t>(p->w) * 4);
		for (int l = 0; l < 4; l++)  // four lines of firs, the near ones taller
			for (int x = 0; x < p->w; x++) {
				const float fx = static_cast<float>(x) / p->h, wide = 0.035f + 0.030f * l;
				float top = 0.f;
				const int near = static_cast<int>(std::floor(fx / wide));
				for (int k = near - 1; k <= near + 1; k++) {
					const float at = (k + 0.5f + 0.5f * (hash(k * 7 + l * 131) - 0.5f)) * wide, tall = (0.10f + 0.07f * l) * (0.55f + 0.7f * hash(k * 13 + l * 57));
					const float d = std::fabs(fx - at) / (tall * 0.24f), saw = 0.12f * (d * 7.f - std::floor(d * 7.f));
					top = std::max(top, tall * (1.f - d - saw));
				}
				ridge[static_cast<size_t>(l) * p->w + x] = 0.40f - 0.10f * l + 0.03f * std::sin(fx * (3.f + l) + l * 2.f) + top;
			}
		for (int y = 0; y < p->h; y++)
			for (int x = 0; x < p->w; x++) {
				const float fx = static_cast<float>(x) / p->h, fy = 1.f - static_cast<float>(y) / p->h;
				const float dx = fx - 1.16f, dy = fy - 0.66f, r = std::sqrt(dx * dx + dy * dy);
				float c[3] = {0.05f + 0.75f * std::exp(-fy * 3.2f), 0.10f + 0.36f * std::exp(-fy * 2.4f), 0.24f + 0.12f * fy};
				const float halo = std::exp(-r * 5.f) * 0.7f, moon = clamp((0.135f - r) * p->h * 0.7f), sea = 0.12f * std::sin(dx * 31.f + 2.f * std::sin(dy * 23.f)) * std::sin(dy * 27.f);
				const float warm[3] = {1.f, 0.86f, 0.58f};
				for (int i = 0; i < 3; i++)
					c[i] += halo * warm[i] * 0.7f, c[i] += moon * (warm[i] * (0.96f + sea) - c[i]);
				for (int l = 0; l < 4; l++)
					if (fy < ridge[static_cast<size_t>(l) * p->w + x]) {
						const float k = 1.f - 0.28f * l;
						c[0] = 0.16f * k * k;
						c[1] = 0.34f * k * k + 0.02f;
						c[2] = 0.33f * k * k + 0.03f;
					}
				for (int n = 0; n < 26; n++) {  // the fireflies
					const float ax = hash(n * 3 + 1) * 1.78f, ay = 0.05f + 0.42f * hash(n * 3 + 2), q = 0.004f + 0.006f * hash(n * 3 + 3);
					const float d2 = ((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay)) / (q * q);
					if (d2 < 60.f) {
						const float g = std::exp(-d2) + 0.25f * std::exp(-d2 * 0.10f);
						c[0] += 0.95f * g;
						c[1] += 0.92f * g;
						c[2] += 0.25f * g;
					}
				}
				uint8_t* q = &p->rgba[4 * (static_cast<size_t>(y) * p->w + x)];
				for (int i = 0; i < 3; i++)
					q[i] = static_cast<uint8_t>(255.f * clamp(c[i]));
			}
		relief(*p);
		colours(*p);
		p->serial = newSerial();
		return p;
	}();
	return one;
}

}  // namespace pictures

/// The list of the patch and the thread that reads it.
class Pictures {
public:
	explicit Pictures(Shelf* shelf) : shelf_(shelf) {}
	~Pictures() {
		{
			std::lock_guard<std::mutex> l(m_);
			quit_ = true;
		}
		stop_.store(true, std::memory_order_release);
		cv_.notify_all();
		if (thread_.joinable())
			thread_.join();
	}
	Pictures(const Pictures&) = delete;
	Pictures& operator=(const Pictures&) = delete;

	// --- the UI thread (none of these waits for a file)
	/// Files and folders; `add`: after the ones that are there, otherwise in their place.
	void open(const std::vector<std::string>& paths, bool add) {
		{
			std::lock_guard<std::mutex> l(m_);
			std::vector<std::string> want;
			if (add)
				want = asked_;
			want.insert(want.end(), paths.begin(), paths.end());
			asked_ = want;
			if (!add)
				note_.clear();
			job_++;
			stop_.store(true, std::memory_order_release);  // the file being read is let go
		}
		if (!thread_.joinable() && !paths.empty())
			thread_ = std::thread([this] { run(); });
		cv_.notify_all();
	}
	void clear() { open({}, false); }
	/// What the patch keeps: the files, the ones that are missing too.
	std::vector<std::string> paths() const {
		std::lock_guard<std::mutex> l(m_);
		return asked_;
	}
	int count() const { return shelf_->count.load(std::memory_order_acquire); }
	bool busy() const { return busy_.load(std::memory_order_acquire); }
	/// Picture `i`; nullptr: not read yet, or never (error()).
	PicturePtr get(int i) const {
		std::lock_guard<std::mutex> l(m_);
		return i >= 0 && i < static_cast<int>(slot_.size()) ? slot_[static_cast<size_t>(i)].pic : nullptr;
	}
	std::string name(int i) const {
		std::lock_guard<std::mutex> l(m_);
		return i >= 0 && i < static_cast<int>(slot_.size()) ? pictures::nameOf(slot_[static_cast<size_t>(i)].path) : std::string();
	}
	std::string error(int i) const {
		std::lock_guard<std::mutex> l(m_);
		return i >= 0 && i < static_cast<int>(slot_.size()) ? slot_[static_cast<size_t>(i)].why : std::string();
	}
	/// The last thing to say ("sunset.jpg: file not found"), once.
	bool takeNote(std::string& out) {
		std::lock_guard<std::mutex> l(m_);
		if (note_.empty())
			return false;
		out = note_;
		note_.clear();
		return true;
	}
	/// (the tools) Every file read, or refused.
	void wait() const {
		while (true) {
			{
				std::lock_guard<std::mutex> l(m_);
				if (!thread_.joinable() || done_ == job_)
					return;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		}
	}

private:
	struct Slot {
		std::string path, why;
		PicturePtr pic;
	};
	Shelf* shelf_;
	mutable std::mutex m_;
	std::condition_variable cv_;
	std::thread thread_;
	std::atomic<bool> stop_{false}, busy_{false};
	bool quit_ = false;
	uint32_t job_ = 0, done_ = 0;
	std::vector<std::string> asked_;
	std::vector<Slot> slot_;
	std::string note_;

	/// The pictures of a folder, by name; a file as it is.
	static std::vector<std::string> files(const std::vector<std::string>& asked, int& left) {
		namespace fs = std::filesystem;
		std::vector<std::string> all;
		for (const std::string& a : asked) {
			std::error_code ec;
			std::vector<std::string> in;
			try {
				const fs::path at = fs::u8path(a);
				if (fs::is_directory(at, ec)) {
					for (fs::directory_iterator it(at, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
						const std::string p = it->path().u8string();
						if (pictures::pictureFile(p) && in.size() < 4096)
							in.push_back(p);
					}
					std::sort(in.begin(), in.end(), before);
				}
				else
					in.push_back(a);
			}
			catch (...) {  // a name the system refuses: kept, and said when it is read
				in.assign(1, a);
			}
			for (std::string& p : in)
				if (std::find(all.begin(), all.end(), p) == all.end())
					all.push_back(std::move(p));
		}
		left = std::max(0, static_cast<int>(all.size()) - kPictures);
		if (left > 0)
			all.resize(kPictures);
		return all;
	}
	/// "img2" before "img10".
	static bool before(const std::string& a, const std::string& b) {
		size_t i = 0, j = 0;
		auto digit = [](char c) { return c >= '0' && c <= '9'; };
		auto low = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
		while (i < a.size() && j < b.size()) {
			if (digit(a[i]) && digit(b[j])) {
				size_t e = i, f = j;
				while (e < a.size() && digit(a[e]))
					e++;
				while (f < b.size() && digit(b[f]))
					f++;
				while (i < e && a[i] == '0')
					i++;
				while (j < f && b[j] == '0')
					j++;
				if (e - i != f - j)
					return e - i < f - j;
				for (; i < e; i++, j++)
					if (a[i] != b[j])
						return a[i] < b[j];
				continue;
			}
			if (low(a[i]) != low(b[j]))
				return low(a[i]) < low(b[j]);
			i++;
			j++;
		}
		return a.size() - i < b.size() - j;
	}
	void run() {
		while (true) {
			std::vector<std::string> want;
			std::vector<Slot> was;
			uint32_t job;
			{
				std::unique_lock<std::mutex> l(m_);
				cv_.wait(l, [this] { return quit_ || done_ != job_; });
				if (quit_)
					return;
				job = job_;
				want = asked_;
				was = slot_;
				stop_.store(false, std::memory_order_release);
			}
			busy_.store(true, std::memory_order_release);
			int left = 0;
			const std::vector<std::string> list = files(want, left);
			const int n = static_cast<int>(list.size()), side = n <= 8 ? 1600 : n <= 16 ? 1280 : 960;
			std::vector<Slot> now(list.size());
			for (int i = 0; i < n; i++) {
				now[i].path = list[i];
				for (const Slot& s : was)
					if (s.pic && s.path == list[i]) {
						std::error_code ec;
						const auto t = std::filesystem::last_write_time(std::filesystem::u8path(s.path), ec);
						if (!ec && t == s.pic->when && std::max(s.pic->w, s.pic->h) <= side)
							now[i].pic = s.pic;
					}
			}
			bool on = true;
			{
				std::lock_guard<std::mutex> l(m_);
				on = !quit_ && job == job_;
				if (on) {
					slot_ = now;
					asked_ = list;  // a folder: its files, from now on
					if (left > 0)
						note_ = "The first " + std::to_string(kPictures) + " pictures (" + std::to_string(left) + " more left out)";
					publish();
				}
			}
			was.clear();
			int bad = 0;
			for (int i = 0; on && i < n; i++) {
				if (now[i].pic)
					continue;
				std::string why;
				PicturePtr p = pictures::read(list[i], side, stop_, why);
				std::lock_guard<std::mutex> l(m_);
				on = !quit_ && job == job_;
				if (!on)
					break;
				slot_[static_cast<size_t>(i)].pic = p;
				slot_[static_cast<size_t>(i)].why = why;
				if (!p) {
					bad++;
					note_ = pictures::nameOf(list[i]) + ": " + why;
					if (bad > 1)
						note_ += " (" + std::to_string(bad) + " not read)";
				}
				publish();
			}
			std::lock_guard<std::mutex> l(m_);
			if (on)
				done_ = job;
			if (done_ == job_)
				busy_.store(false, std::memory_order_release);
		}
	}
	/// (the lock held) What the audio thread sees.
	void publish() {
		for (int i = 0; i < kPictures; i++)
			shelf_->rgb[i].store(i < static_cast<int>(slot_.size()) && slot_[static_cast<size_t>(i)].pic ? slot_[static_cast<size_t>(i)].pic->rgb : 0u, std::memory_order_relaxed);
		shelf_->count.store(static_cast<int>(slot_.size()), std::memory_order_release);
	}
};

}  // namespace luciole
