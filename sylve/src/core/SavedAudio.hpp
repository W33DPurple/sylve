#pragma once
// The WAVs a machine keeps beside its patch, written only when their sound changed
// (corrlis): Rack saves the patch every 15 s, on the thread that draws the screen.
#include <system.hpp>
#include <cstdint>
#include <cstring>
#include <string>

namespace core {

/// What `bytes` of memory hold, as a number (some GB a second), from `seed`.
inline uint64_t soundKey(const void* data, size_t bytes, uint64_t seed = 1) {
	const unsigned char* p = static_cast<const unsigned char*>(data);
	uint64_t h[4] = {seed ^ 0x9E3779B97F4A7C15ull, seed + 0xC2B2AE3D27D4EB4Full, seed ^ 0x165667B19E3779F9ull, seed + 0x27D4EB2F165667C5ull};
	auto mix = [](uint64_t a, uint64_t w) {
		a = (a ^ w) * 0x9FB21C651E98DF25ull;
		return a ^ (a >> 32);
	};
	size_t n = bytes / 32;
	for (size_t i = 0; i < n; i++, p += 32) {
		uint64_t w[4];
		std::memcpy(w, p, 32);
		for (int k = 0; k < 4; k++)
			h[k] = mix(h[k], w[k]);
	}
	unsigned char rest[32] = {};
	std::memcpy(rest, p, bytes - n * 32);
	uint64_t w[4];
	std::memcpy(w, rest, 32);
	uint64_t r = bytes;
	for (int k = 0; k < 4; k++)
		r = mix(r, mix(h[k], w[k]));
	return r ? r : 1;
}
/// ... with a number of its own beside (a rate, a length, a place).
inline uint64_t soundKeyWith(uint64_t key, double v) { return soundKey(&v, sizeof(v), key); }
/// A few thousand places of it: another number = another sound, read in no time.
inline uint64_t soundProbe(const void* data, size_t bytes, double beside) {
	const unsigned char* p = static_cast<const unsigned char*>(data);
	const size_t step = bytes / 4096 / 8 * 8 + 8;
	uint64_t r = soundKeyWith(bytes + 1, beside);
	for (size_t i = 0; i + 8 <= bytes; i += step) {
		uint64_t w;
		std::memcpy(&w, p + i, 8);
		r = (r ^ w) * 0x9FB21C651E98DF25ull;
		r ^= r >> 32;
	}
	return r;
}

/// A file of the patch: what was written there last. Another folder, a file gone or
/// cut short, another sound: to be written.
struct SavedAudio {
	uint64_t key = 0, size = 0;
	std::string path;
	bool holds(const std::string& p, uint64_t k) const {
		return key != 0 && k == key && p == path && rack::system::isFile(p) && rack::system::getFileSize(p) == size;
	}
	void wrote(const std::string& p, uint64_t k, bool ok) {
		key = ok ? k : 0;
		path = p;
		size = ok ? rack::system::getFileSize(p) : 0;
	}
	// The same for a sound that moves most of the time (a tape that turns): its probe tells,
	// the whole of it is read only once it stands still.
	uint64_t probe = 0, seen = 0;
	bool holdsMoving(const std::string& p, const void* data, size_t bytes, double beside) {
		const uint64_t was = probe;
		probe = soundProbe(data, bytes, beside);
		seen = was == probe ? soundKeyWith(soundKey(data, bytes), beside) : 0;
		return seen != 0 && holds(p, seen);
	}
	void wroteMoving(const std::string& p, bool ok) { wrote(p, seen, ok); }
};

}  // namespace core
