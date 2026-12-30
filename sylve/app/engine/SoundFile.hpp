#pragma once
// A sound file read whole for the audio tracks: converted to the engine's rate, 16 bits under
// the file's own peak, its tempo found. Pure C++ (app/tests/audio_check.cpp). A thread of its own.
#include "../../src/instruments/SampleIO.hpp"
#include "../../src/machines/recolte/BreakCut.hpp"
#include "../../src/machines/recolte/TempoDetect.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <new>
#include <string>
#include <vector>

namespace appeng {

struct Sound {
	enum State { LOADING, READY, MISSING };
	std::string path;
	std::atomic<int> state{LOADING};
	// once READY, never changed
	std::string why;           // MISSING: in a few words
	float rate = 48000.f;      // of the engine: converted when read
	int64_t frames = 0;
	int channels = 1;
	float scale = 1.f;         // of the 16 bits: the file's peak is theirs
	std::vector<int16_t> data;
	std::vector<int8_t> wave;  // lowest and highest of each kWave frames
	float bpm = 0.f;           // by its name, or found; 0: not known
	static constexpr int kWave = 256;
	double seconds() const { return frames / double(rate); }
	bool ready() const { return state.load(std::memory_order_acquire) == READY; }
};

// --- read whole, converted to the engine's rate, 16 bits under the file's own peak

namespace sound {
constexpr double kPi = 3.14159265358979323846;
#ifdef _WIN32
inline FILE* openRead(const std::string& path) { return _wfopen(std::filesystem::u8path(path).c_str(), L"rb"); }
inline int seek64(FILE* f, int64_t at, int how) { return _fseeki64(f, at, how); }
inline int64_t tell64(FILE* f) { return _ftelli64(f); }
#else
inline FILE* openRead(const std::string& path) { return std::fopen(path.c_str(), "rb"); }
inline int seek64(FILE* f, int64_t at, int how) { return fseeko(f, off_t(at), how); }
inline int64_t tell64(FILE* f) { return int64_t(ftello(f)); }
#endif
struct WavFile {
	FILE* f = nullptr;
	bool truncated = false;
	bool found = false;  // there is a file
	int format = 0, channels = 0, bits = 0;
	uint32_t rate = 0;
	int64_t from = 0, frames = 0;
	~WavFile() { if (f) std::fclose(f); }
	/// False: not a WAV that can be read.
	bool open(const std::string& path) {
		f = openRead(path);
		if (!f) return false;
		found = true;
		uint8_t h[40];
		if (std::fread(h, 1, 12, f) != 12 || std::memcmp(h, "RIFF", 4) || std::memcmp(h + 8, "WAVE", 4)) return false;
		const bool unfinished = grain::WavIO::u32(h + 4) == 36;
		seek64(f, 0, SEEK_END);
		const int64_t end = tell64(f);
		int64_t at = 12, bytes = 0;
		while (at + 8 <= end) {
			seek64(f, at, SEEK_SET);
			if (std::fread(h, 1, 8, f) != 8) break;
			int64_t size = grain::WavIO::u32(h + 4);
			at += 8;
			if (!std::memcmp(h, "data", 4)) {
				// Sylve writes its 44-byte header before recording and fixes both
				// lengths on close. Recover complete frames in memory only.
				if (!size && unfinished && at == 44 && (channels == 1 || channels == 2)
				    && ((format == 1 && bits == 24) || (format == 3 && bits == 32))) {
					from = at;
					bytes = end - at;
					break;
				}
				truncated = size > end - at;
			}
			size = std::min(size, end - at);
			if (!std::memcmp(h, "fmt ", 4) && size >= 16) {
				const size_t n = size_t(std::min<int64_t>(size, 40));
				if (std::fread(h, 1, n, f) != n) return false;
				format = grain::WavIO::u16(h), channels = grain::WavIO::u16(h + 2), rate = grain::WavIO::u32(h + 4), bits = grain::WavIO::u16(h + 14);
				if (format == 0xFFFE && n >= 26) format = grain::WavIO::u16(h + 24);
			}
			else if (!std::memcmp(h, "data", 4)) from = at, bytes = size;
			at += size + (size & 1);
		}
		if (!from || channels < 1 || channels > 32 || rate < 1000 || rate > 384000 || bits < 8 || bits > 32 || bits % 8) return false;
		if (format != 1 && !(format == 3 && bits == 32)) return false;
		frames = bytes / (channels * bits / 8);
		return true;
	}
	void rewind() { seek64(f, from, SEEK_SET); }
	/// The next frames, one or two channels: how many there were.
	int read(float* out, int n, std::vector<uint8_t>& b) {
		const int size = bits / 8, step = size * channels, ch = std::min(2, channels);
		b.resize(size_t(n) * step);
		const int got = int(std::fread(b.data(), size_t(step), size_t(n), f));
		for (int i = 0; i < got; i++)
			for (int c = 0; c < ch; c++) {
				const uint8_t* p = b.data() + size_t(i) * step + c * size;
				float v;
				if (format == 3) std::memcpy(&v, p, 4), v = std::isfinite(v) ? v : 0.f;
				else if (size == 1) v = (p[0] - 128) / 128.f;
				else if (size == 2) v = int16_t(grain::WavIO::u16(p)) / 32768.f;
				else if (size == 3) v = float(int32_t((uint32_t(p[0]) << 8) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 24)) / 2147483648.0);
				else v = float(int32_t(grain::WavIO::u32(p)) / 2147483648.0);
				out[size_t(i) * ch + c] = v;
			}
		return got;
	}
};

/// A windowed sinc between two rates; the frames before the first and after the last are silent.
struct Rate {
	static constexpr int kSide = 24;
	int64_t up, down;  // a frame out moves on by down / up
	int phases = 1, side = kSide;
	std::vector<float> table;  // phases x 2 side
	Rate(int64_t from, int64_t to) {
		const int64_t g = std::max<int64_t>(1, gcd(from, to));
		up = to / g, down = from / g;
		phases = int(std::min<int64_t>(up, 1024));
		const double cut = 0.97 * std::min(1.0, double(to) / double(from));
		side = std::min(256, int(std::ceil(kSide / std::min(1.0, double(to) / double(from)))));
		table.resize(size_t(phases) * 2 * side);
		for (int p = 0; p < phases; p++) {
			double sum = 0.0;
			float* t = &table[size_t(p) * 2 * side];
			for (int k = 0; k < 2 * side; k++) {
				const double x = k - side + 1 - double(p) / phases, w = x / side;
				const double s = std::fabs(x) < 1e-9 ? cut : std::sin(sound::kPi * cut * x) / (sound::kPi * x);
				t[k] = std::fabs(w) >= 1.0 ? 0.f : float(s * (0.42 + 0.5 * std::cos(sound::kPi * w) + 0.08 * std::cos(2.0 * sound::kPi * w)));
				sum += t[k];
			}
			for (int k = 0; k < 2 * side; k++) t[k] = float(t[k] / sum);
		}
	}
	static int64_t gcd(int64_t a, int64_t b) { return b ? gcd(b, a % b) : a; }
};
constexpr double kMostSeconds = 30 * 60.0;
}  // namespace sound

inline void loadSound(Sound& s) {
	auto no = [&](const char* why) { s.why = why, s.data.clear(), s.state.store(Sound::MISSING, std::memory_order_release); };
	sound::WavFile w;
	std::vector<float> all;  // an AIFF: at once
	int64_t from = 0;
	const bool wav = w.open(s.path);
	if (!w.found) return no("not found");
	if (w.truncated) return no("truncated WAV");
	double rate = w.rate;
	if (wav) s.channels = std::min(2, w.channels), from = w.frames;
	else {
		sound::seek64(w.f, 0, SEEK_END);
		const int64_t size = sound::tell64(w.f);
		if (size > (int64_t(700) << 20)) return no("too long");
		std::vector<uint8_t> file(size_t(std::max<int64_t>(0, size)));
		sound::seek64(w.f, 0, SEEK_SET);
		file.resize(std::fread(file.data(), 1, file.size(), w.f));
		grain::Sample a;
		if (!grain::parseAudio(file, a, float(sound::kMostSeconds)) || a.frames <= 0) return no("not a WAV or AIFF file Sylve can read");
		a.data.resize(size_t(a.frames) * 2);
		all.swap(a.data), s.channels = 2, from = a.frames, rate = a.rate;
	}
	if (from <= 0) return no("empty");
	if (from / rate > sound::kMostSeconds) return no("longer than 30 minutes");
	const int ch = s.channels, kPart = 65536;
	std::vector<uint8_t> bytes;
	std::vector<float> part(size_t(kPart) * ch);
	int64_t at = 0;
	auto start = [&] { at = 0; if (wav) w.rewind(); };
	auto more = [&](float* out, int n) {  // always n: silence after the end
		int got = 0;
		if (at < from) {
			const int m = int(std::min<int64_t>(n, from - at));
			if (wav) got = w.read(out, m, bytes), w.truncated |= got != m;
			else std::copy(all.begin() + at * ch, all.begin() + (at + m) * ch, out), got = m;
		}
		std::fill(out + size_t(got) * ch, out + size_t(n) * ch, 0.f), at += n;
	};
	float top = 0.f;
	for (start(); at < from;) {
		more(part.data(), kPart);
		for (float v : part) top = std::max(top, std::fabs(v));
	}
	const bool same = std::fabs(rate - s.rate) < 0.5;
	const bool plain = same && wav && w.format == 1 && w.bits == 16;  // its own bits
	const float peak = plain ? 1.f : std::max(1e-6f, top) * (same ? 1.f : 1.12f);  // what is between the samples goes over them
	s.scale = plain ? 1.f / 32768.f : peak / 32767.f;
	const float g = 1.f / s.scale;
	auto bits = [&](float v) { return int16_t(std::lrint(std::min(32767.f, std::max(-32768.f, v * g)))); };
	try {
		if (same) {
			s.frames = from, s.data.resize(size_t(from) * ch);
			for (start(); at < from;) {
				const int64_t a = at;
				more(part.data(), kPart);
				for (int64_t k = 0, n = std::min<int64_t>(kPart, from - a) * ch; k < n; k++) s.data[size_t(a * ch + k)] = bits(part[size_t(k)]);
			}
		}
		else {
			const sound::Rate r(std::llround(rate), std::llround(s.rate));
			s.frames = (from * r.up + r.down - 1) / r.down, s.data.resize(size_t(s.frames) * ch);
			// `win`: the file from the frame `w0` on
			std::vector<float> win(size_t(2 * r.side) * ch, 0.f);
			int64_t w0 = -2 * r.side;
			start();
			for (int64_t i = 0; i < s.frames; i++) {
				const int64_t n = i * r.down, c = n / r.up;
				const int ph = int((n % r.up) * r.phases / r.up);
				const int64_t a = c - r.side + 1;
				while (w0 + int64_t(win.size()) / ch < a + 2 * r.side) {  // more of the file, less of what is behind
					const int64_t gone = std::min(int64_t(win.size()) / ch, std::max<int64_t>(0, a - w0));
					win.erase(win.begin(), win.begin() + gone * ch), w0 += gone;
					const size_t was = win.size();
					win.resize(was + size_t(kPart) * ch);
					more(win.data() + was, kPart);
				}
				const float* t = &r.table[size_t(ph) * 2 * r.side];
				const float* x = win.data() + (a - w0) * ch;
				for (int q = 0; q < ch; q++) {
					float v = 0.f;
					for (int k = 0; k < 2 * r.side; k++) v += t[k] * x[k * ch + q];
					s.data[size_t(i * ch + q)] = bits(v);
				}
			}
		}
	}
	catch (std::bad_alloc&) { return no("too big for the memory left"); }
	if (w.truncated) return no("short WAV read");
	s.wave.assign(size_t(s.frames / Sound::kWave + 1) * 2, 0);
	for (int64_t i = 0; i < s.frames; i++)
		for (int q = 0; q < ch; q++) {
			int8_t* p = &s.wave[size_t(i / Sound::kWave) * 2];
			const int8_t v = int8_t(s.data[size_t(i * ch + q)] / 256);
			p[0] = std::min(p[0], v), p[1] = std::max(p[1], v);
		}
	// its tempo: said by its name, else found in its first minute
	s.bpm = breakcut::bpmOfName(std::filesystem::u8path(s.path).stem().u8string().c_str());
	if (!(s.bpm > 0.f)) {
		const int n = int(std::min<int64_t>(s.frames, int64_t(60.0 * s.rate)));
		std::vector<int16_t> two;
		if (ch == 1) {
			two.resize(size_t(n) * 2);
			for (int k = 0; k < n; k++) two[size_t(k) * 2] = two[size_t(k) * 2 + 1] = s.data[size_t(k)];
		}
		const recolte::TempoGuess t = recolte::detectTempo(ch == 1 ? two.data() : s.data.data(), n, s.rate);
		if (t.bpm > 0.f && t.confidence >= recolte::kTempoSure) {
			s.bpm = t.bpm;
			const double beats = s.seconds() * t.bpm / 60.0, round = std::round(beats / 4.0) * 4.0;
			if (round >= 4.0 && std::fabs(beats - round) < 0.02 * round) s.bpm = float(round * 60.0 / s.seconds());  // a loop: whole bars, to the sample
		}
	}
	s.state.store(Sound::READY, std::memory_order_release);
}

}  // namespace appeng
