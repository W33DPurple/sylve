// Reading and writing WAV files, without any library: the layers kept with
// the patch, the files loaded into a layer from the menu (the USB drive of the
// hardware [Manual p.47, p.51]), and the renders.
//
// Read: RIFF/WAVE, PCM 8, 16, 24 and 32 bit, IEEE float 32 and 64 bit, plain
// or WAVE_FORMAT_EXTENSIBLE, any rate. One channel is kept as mono; two or
// more keep the first two as a stereo pair (firmware 2 keeps the stereo of
// stereo samples [Manual p.44: "preserving the stereo placement of stereo
// samples loaded into the arbhar"]).
// Write: 1 or 2 channels, 24 bit PCM (the format the hardware exports,
// 48 kHz / 24 bit [Manual 1.6 p.36]) or 32 bit float.
//
// Adapted from GRANULAR/src/dsp/Wav.hpp of this repository (same author, same
// licence): stereo kept, 24 bit writer added.
//
// When this header is included after <rack.hpp> on Windows, fopen is Rack's
// UTF-8 version, so paths with accents work.
#pragma once

#include <cstdio>
#include <string>
#include <vector>

#include "Common.hpp"

namespace arbhar {

namespace wavdetail {
inline uint32_t u32(const unsigned char* p) {
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}
inline uint16_t u16(const unsigned char* p) {
	return (uint16_t) (p[0] | (p[1] << 8));
}
inline void put32(unsigned char* p, uint32_t v) {
	p[0] = v & 255;
	p[1] = (v >> 8) & 255;
	p[2] = (v >> 16) & 255;
	p[3] = (v >> 24) & 255;
}
inline void put16(unsigned char* p, uint16_t v) {
	p[0] = v & 255;
	p[1] = (v >> 8) & 255;
}
}  // namespace wavdetail

/** Audio read from a file: `frames` frames, interleaved stereo (L = R for a
mono file), -1..+1 full scale. */
struct WavData {
	std::vector<float> lr;
	size_t frames = 0;
	bool stereo = false;
	float rate = 48000.f;
};

/** Reads at most `maxSeconds` of the file. Returns false and sets `error` (in
French: it is shown to the user) on failure. */
inline bool readWav(const std::string& path, WavData& out, float maxSeconds, std::string& error) {
	using namespace wavdetail;
	out = WavData();
	FILE* f = std::fopen(path.c_str(), "rb");
	if (!f) {
		error = "file not found";
		return false;
	}
	struct Closer {
		FILE* f;
		~Closer() {
			std::fclose(f);
		}
	} closer{f};

	unsigned char head[12];
	if (std::fread(head, 1, 12, f) != 12 || std::memcmp(head, "RIFF", 4) != 0 || std::memcmp(head + 8, "WAVE", 4) != 0) {
		error = "this is not a WAV file";
		return false;
	}
	int format = 0, channels = 0, bits = 0, blockAlign = 0;
	uint32_t sampleRate = 0;
	bool haveFmt = false;
	for (;;) {
		unsigned char ck[8];
		if (std::fread(ck, 1, 8, f) != 8) {
			error = "no audio data in this file";
			return false;
		}
		uint32_t size = u32(ck + 4);
		if (std::memcmp(ck, "fmt ", 4) == 0) {
			unsigned char fmt[40] = {};
			uint32_t n = std::min<uint32_t>(size, 40);
			if (size < 16 || std::fread(fmt, 1, n, f) != n) {
				error = "damaged WAV header";
				return false;
			}
			format = u16(fmt);
			channels = u16(fmt + 2);
			sampleRate = u32(fmt + 4);
			blockAlign = u16(fmt + 12);
			bits = u16(fmt + 14);
			if (format == 0xFFFE && n >= 26)
				format = u16(fmt + 24);
			haveFmt = true;
			long skip = (long) (size - n) + (size & 1);
			if (skip > 0)
				std::fseek(f, skip, SEEK_CUR);
		}
		else if (std::memcmp(ck, "data", 4) == 0) {
			if (!haveFmt) {
				error = "damaged WAV header";
				return false;
			}
			int bytes = bits / 8;
			bool okFormat = (format == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32)) || (format == 3 && (bits == 32 || bits == 64));
			if (!okFormat || channels < 1 || channels > 64 || sampleRate < 1000 || sampleRate > 768000) {
				error = "format WAV non pris en charge (PCM 8/16/24/32 bits ou flottant 32/64 bits)";
				return false;
			}
			if (blockAlign < bytes * channels)
				blockAlign = bytes * channels;
			out.rate = (float) sampleRate;
			out.stereo = channels >= 2;
			uint64_t frames = size / (uint32_t) blockAlign;
			uint64_t maxFrames = (uint64_t) ((double) maxSeconds * sampleRate);
			bool toEnd = size == 0 || size == 0xFFFFFFFFu;
			if (toEnd || frames > maxFrames)
				frames = maxFrames;
			out.lr.reserve((size_t) frames * 2);
			std::vector<unsigned char> buf((size_t) blockAlign * 4096);
			auto sample = [&](const unsigned char* p) -> float {
				double v;
				if (format == 3) {
					if (bits == 32) {
						float x;
						std::memcpy(&x, p, 4);
						v = x;
					}
					else {
						double x;
						std::memcpy(&x, p, 8);
						v = x;
					}
				}
				else if (bits == 8)
					v = (p[0] - 128) / 128.0;
				else if (bits == 16)
					v = (int16_t) u16(p) / 32768.0;
				else if (bits == 24)
					v = (double) ((int32_t) ((p[0] << 8) | (p[1] << 16) | ((uint32_t) p[2] << 24)) >> 8) / 8388608.0;
				else
					v = (int32_t) u32(p) / 2147483648.0;
				float m = (float) v;
				return std::isfinite(m) ? clampf(m, -2.f, 2.f) : 0.f;
			};
			while (frames > 0) {
				size_t want = (size_t) std::min<uint64_t>(frames, 4096);
				size_t got = std::fread(buf.data(), (size_t) blockAlign, want, f);
				if (got == 0)
					break;
				for (size_t i = 0; i < got; i++) {
					const unsigned char* p = buf.data() + i * blockAlign;
					float l = sample(p);
					float r = channels >= 2 ? sample(p + bytes) : l;
					out.lr.push_back(l);
					out.lr.push_back(r);
				}
				frames -= got;
			}
			out.frames = out.lr.size() / 2;
			if (out.frames == 0) {
				error = "no audio data in this file";
				return false;
			}
			return true;
		}
		else
			std::fseek(f, (long) size + (long) (size & 1), SEEK_CUR);
	}
}

/** `channels` (1 or 2) interleaved, 24 bit PCM; `fullScale` is the value
written as full scale. */
inline bool writeWav24(const std::string& path, const float* interleaved, size_t frames, int channels, float rate, float fullScale) {
	using namespace wavdetail;
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f)
		return false;
	unsigned char h[44];
	uint32_t bytes = (uint32_t) (frames * channels * 3);
	std::memcpy(h, "RIFF", 4);
	put32(h + 4, 36 + bytes);
	std::memcpy(h + 8, "WAVEfmt ", 8);
	put32(h + 16, 16);
	put16(h + 20, 1);
	put16(h + 22, (uint16_t) channels);
	put32(h + 24, (uint32_t) std::lround(rate));
	put32(h + 28, (uint32_t) std::lround(rate) * channels * 3);
	put16(h + 32, (uint16_t) (channels * 3));
	put16(h + 34, 24);
	std::memcpy(h + 36, "data", 4);
	put32(h + 40, bytes);
	bool ok = std::fwrite(h, 1, 44, f) == 44;
	std::vector<unsigned char> buf(frames * channels * 3);
	for (size_t i = 0; i < frames * channels; i++) {
		float v = clampf(finite(interleaved[i]) / fullScale, -1.f, 1.f);
		int32_t s = (int32_t) std::lround(v * 8388607.f);
		buf[3 * i] = s & 255;
		buf[3 * i + 1] = (s >> 8) & 255;
		buf[3 * i + 2] = (s >> 16) & 255;
	}
	ok = ok && std::fwrite(buf.data(), 1, buf.size(), f) == buf.size();
	return std::fclose(f) == 0 && ok;
}

/** `channels` (1 or 2) interleaved, 32 bit float, the values divided by
`fullScale` (the renders: 10 V = full scale). */
inline bool writeWavFloat(const std::string& path, const float* interleaved, size_t frames, int channels, float rate, float fullScale) {
	using namespace wavdetail;
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f)
		return false;
	unsigned char h[44];
	uint32_t bytes = (uint32_t) (frames * channels * 4);
	std::memcpy(h, "RIFF", 4);
	put32(h + 4, 36 + bytes);
	std::memcpy(h + 8, "WAVEfmt ", 8);
	put32(h + 16, 16);
	put16(h + 20, 3);
	put16(h + 22, (uint16_t) channels);
	put32(h + 24, (uint32_t) std::lround(rate));
	put32(h + 28, (uint32_t) std::lround(rate) * channels * 4);
	put16(h + 32, (uint16_t) (channels * 4));
	put16(h + 34, 32);
	std::memcpy(h + 36, "data", 4);
	put32(h + 40, bytes);
	bool ok = std::fwrite(h, 1, 44, f) == 44;
	std::vector<float> buf(frames * channels);
	for (size_t i = 0; i < buf.size(); i++)
		buf[i] = finite(interleaved[i]) / fullScale;
	ok = ok && std::fwrite(buf.data(), 4, buf.size(), f) == buf.size();
	return std::fclose(f) == 0 && ok;
}

}  // namespace arbhar
