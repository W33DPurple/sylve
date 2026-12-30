#pragma once
// The takes of Push RECOLTE as WAV files: 16-bit PCM, stereo, the rate they
// were recorded at (full scale = 10 V, as in the engine). The reader also takes
// mono, 24-bit and 32-bit float files (a take put there by hand). Pure C++17,
// UI thread only (tests/test_recolte.cpp).
// (2026-11-13, ultime) The paths are UTF-8 (Rack's), opened through
// std::filesystem::u8path (a folder "Hélène" no longer fails on Windows); a
// file is read up to kReadMax bytes (what 64 s of the biggest format take: a
// huge file no longer fills the memory); 8-bit and 32-bit integer PCM read too.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace recolte {

struct Wav {
	static uint32_t u32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<uint32_t>(p[3]) << 24); }
	static uint16_t u16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }

	/// `data`: interleaved stereo, `frames` frames.
	static bool write(const std::string& path, const int16_t* data, int frames, float rate) {
		// Validate before opening the destination, which truncates an existing take.
		if (frames < 0 || (frames && !data) || static_cast<uint32_t>(frames) > (UINT32_MAX - 36u) / 4u ||
		    !(rate >= 1.f && rate < 1073741824.f))
			return false;
		std::ofstream f;
		try {
			f.open(std::filesystem::u8path(path), std::ios::binary);
		}
		catch (...) {
			return false;
		}
		if (!f)
			return false;
		auto w32 = [&](uint32_t v) {
			uint8_t b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)};
			f.write(reinterpret_cast<char*>(b), 4);
		};
		auto w16 = [&](uint16_t v) {
			uint8_t b[2] = {uint8_t(v), uint8_t(v >> 8)};
			f.write(reinterpret_cast<char*>(b), 2);
		};
		uint32_t sr = static_cast<uint32_t>(rate + 0.5f);
		uint32_t bytes = static_cast<uint32_t>(frames) * 4;
		f.write("RIFF", 4);
		w32(36 + bytes);
		f.write("WAVE", 4);
		f.write("fmt ", 4);
		w32(16);
		w16(1);  // PCM
		w16(2);
		w32(sr);
		w32(sr * 4);
		w16(4);
		w16(16);
		f.write("data", 4);
		w32(bytes);
		// Little-endian samples, written as bytes (whatever the host).
		std::vector<uint8_t> out(static_cast<size_t>(frames) * 4);
		for (size_t i = 0; i < static_cast<size_t>(frames) * 2; i++) {
			uint16_t v = static_cast<uint16_t>(data[i]);
			out[i * 2] = static_cast<uint8_t>(v);
			out[i * 2 + 1] = static_cast<uint8_t>(v >> 8);
		}
		f.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
		f.close();  // Include errors flushing buffered audio in the result.
		return static_cast<bool>(f);
	}

	/// Into `out` (resized to `capFrames` * 2: the engine's buffer size, the
	/// part past the take left at zero). False when unreadable; a longer file
	/// is cut at `capFrames`.
	/// (2026-11-13, ultime) What is read of a file at most: 64 s of stereo
	/// 32-bit at 96 kHz and its headers. (2026-12-11, long WAV) 120 MB: the
	/// longest file RECOLTE takes (300 s at 48 kHz) in stereo 32-bit; a bigger
	/// file is said cut (`cut`), and RECOLTE refuses it.
	static constexpr uintmax_t kReadMax = uintmax_t(120) << 20;
	static bool read(const std::string& path, int capFrames, std::vector<int16_t>& out, int& frames, float& rate) {
		return read(path, capFrames, out, frames, rate, capFrames, 0.f, nullptr);
	}
	/// (2026-12-11, long WAV) `out` sized on the file: its frames and
	/// `padSeconds` of zeros after them, never fewer than `minFrames` (the
	/// engine's buffer); `cut` (when given) says the file had more than
	/// `capFrames` frames, or more bytes than kReadMax.
	/// (1.3) `readMax`: another limit than kReadMax, for who takes longer files; `stop` (when given): true = the
	/// reading is let go, between two pieces of 4 MB.
	static bool read(const std::string& path, int capFrames, std::vector<int16_t>& out, int& frames, float& rate, int minFrames, float padSeconds,
	                 bool* cut, uintmax_t readMax = kReadMax, const std::atomic<bool>* stop = nullptr, float seconds = 0.f) {
		if (cut)
			*cut = false;
		std::vector<uint8_t> bytes;
		try {
			namespace fs = std::filesystem;
			fs::path p = fs::u8path(path);
			std::error_code ec;
			uintmax_t size = fs::file_size(p, ec);
			if (ec)
				return false;
			std::ifstream f(p, std::ios::binary);
			if (!f)
				return false;
			if (cut && size > readMax)
				*cut = true;
			bytes.resize(static_cast<size_t>(size < readMax ? size : readMax));
			size_t got = 0;
			while (got < bytes.size() && f) {
				if (stop && stop->load(std::memory_order_acquire))
					return false;
				f.read(reinterpret_cast<char*>(bytes.data() + got), static_cast<std::streamsize>(std::min(bytes.size() - got, size_t(4) << 20)));
				got += static_cast<size_t>(f.gcount() < 0 ? 0 : f.gcount());
			}
			bytes.resize(got);
		}
		catch (...) {
			return false;
		}
		if (bytes.size() < 12 || std::memcmp(&bytes[0], "RIFF", 4) != 0 || std::memcmp(&bytes[8], "WAVE", 4) != 0)
			return false;
		size_t pos = 12;
		int format = 0, channels = 0, bits = 0;
		uint32_t sr = 0;
		const uint8_t* pcm = nullptr;
		size_t pcmSize = 0;
		while (pos + 8 <= bytes.size()) {
			const uint8_t* id = &bytes[pos];
			uint32_t size = u32(&bytes[pos + 4]);
			pos += 8;
			if (pos + size > bytes.size())
				size = static_cast<uint32_t>(bytes.size() - pos);
			if (std::memcmp(id, "fmt ", 4) == 0 && size >= 16) {
				format = u16(&bytes[pos]);
				channels = u16(&bytes[pos + 2]);
				sr = u32(&bytes[pos + 4]);
				bits = u16(&bytes[pos + 14]);
				if (format == 0xFFFE && size >= 26)
					format = u16(&bytes[pos + 24]);
			}
			else if (std::memcmp(id, "data", 4) == 0) {
				pcm = bytes.data() + pos;  // Empty data chunk at EOF.
				pcmSize = size;
			}
			pos += size + (size & 1);
		}
		bool isFloat = format == 3 && bits == 32;
		bool isPcm = format == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
		if (!pcm || channels < 1 || channels > 2 || sr < 1000 || sr > 384000 || (!isFloat && !isPcm))
			return false;
		int per = bits / 8;
		int64_t n = static_cast<int64_t>(pcmSize / (static_cast<size_t>(per) * channels));
		if (seconds > 0.f) capFrames = std::min(capFrames, int(seconds * sr));
		frames = static_cast<int>(n < capFrames ? n : capFrames);
		if (cut && n > capFrames)
			*cut = true;
		rate = static_cast<float>(sr);
		int64_t room = frames + (padSeconds > 0.f ? static_cast<int64_t>(std::ceil(padSeconds * static_cast<double>(sr))) + 4 : 0);
		out.assign(static_cast<size_t>(room > minFrames ? room : minFrames) * 2, 0);
		for (int i = 0; i < frames; i++)
			for (int c = 0; c < 2; c++) {
				int sc = c < channels ? c : channels - 1;
				const uint8_t* p = pcm + (static_cast<size_t>(i) * channels + sc) * per;
				int16_t v;
				if (isFloat) {
					float x;
					std::memcpy(&x, p, 4);
					if (std::isnan(x))
						x = 0.f;
					x = x < -1.f ? -1.f : (x > 1.f ? 1.f : x);
					v = static_cast<int16_t>(x * 32767.f);
				}
				else if (bits == 16)
					v = static_cast<int16_t>(u16(p));
				else if (bits == 8)
					v = static_cast<int16_t>((static_cast<int>(p[0]) - 128) * 256);  // unsigned
				else if (bits == 32)
					v = static_cast<int16_t>((p[2] | (p[3] << 8)));
				else
					v = static_cast<int16_t>((p[1] | (p[2] << 8)));
				out[static_cast<size_t>(i) * 2 + c] = v;
			}
		return frames > 0;
	}
};

}  // namespace recolte
