#pragma once
// Sounds for Push Grain: the in-memory sample and a minimal WAV reader /
// writer (PCM 8/16/24/32 and float 32, mono or stereo); (2026-11-04) an
// AIFF / AIFC reader beside it, for FORÊT's samples. Pure C++, no Rack,
// so it is covered by the host unit tests.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace grain {

constexpr int kSlices = 32;
constexpr float kMaxSeconds = 8.f;

/// One recorded or loaded sound. Interleaved stereo, values in -1..1
/// (input volts / 5). `rate` is the rate it was captured at, so playback
/// stays right when the engine runs at another rate.
struct Sample {
	std::vector<float> data;
	int frames = 0;
	float rate = 48000.f;
	float energy[kSlices] = {};
	int sliceStart[kSlices] = {};  // first frame of each pad's slice; -1 = pad unused
	bool autoSlice = true;         // cut on transients (a voice, a loop) instead of 32 equal parts
#ifdef PUSHRACK_APP
	char name[40] = {};            // (app) its file, as the page says it; empty: recorded here
#endif

	bool empty() const { return frames <= 0; }
	int sliceCount() const {
		int n = 0;
		for (int k = 0; k < kSlices; k++)
			if (sliceStart[k] >= 0)
				n++;
		return n;
	}
	int sliceEnd(int k) const {
		for (int j = k + 1; j < kSlices; j++)
			if (sliceStart[j] >= 0)
				return sliceStart[j];
		return frames;
	}
	/// The pad whose slice contains `pos` (frames), or -1.
	int sliceAt(double pos) const {
		int found = -1;
		for (int k = 0; k < kSlices; k++)
			if (sliceStart[k] >= 0 && pos >= sliceStart[k])
				found = k;
		return found;
	}
	float seconds() const { return rate > 0.f ? frames / rate : 0.f; }
	void clear() {
		frames = 0;
		std::memset(energy, 0, sizeof(energy));
#ifdef PUSHRACK_APP
		name[0] = 0;
#endif
	}
	void ensureCapacity(int f) {
		if (f > 0 && static_cast<int>(data.size()) < f * 2)
			data.resize(static_cast<size_t>(f) * 2, 0.f);
	}
	int capacityFrames() const { return static_cast<int>(data.size() / 2); }
	/// O(1) exchange of contents (buffers included): safe on the engine thread.
	void swapWith(Sample& o) {
		data.swap(o.data);
		std::swap(frames, o.frames);
		std::swap(rate, o.rate);
		std::swap(autoSlice, o.autoSlice);
		std::swap_ranges(energy, energy + kSlices, o.energy);
		std::swap_ranges(sliceStart, sliceStart + kSlices, o.sliceStart);
#ifdef PUSHRACK_APP
		std::swap_ranges(name, name + sizeof(name), o.name);
#endif
	}
	/// Bounded copy into an already allocated buffer (no reallocation when
	/// the capacity is enough).
	void copyFrom(const Sample& o) {
		int n = std::min(o.frames, capacityFrames() > 0 ? capacityFrames() : o.frames);
		ensureCapacity(n);
		std::copy_n(o.data.begin(), static_cast<size_t>(n) * 2, data.begin());
		frames = n;
		rate = o.rate;
		autoSlice = o.autoSlice;
		std::copy(o.energy, o.energy + kSlices, energy);
		std::copy(o.sliceStart, o.sliceStart + kSlices, sliceStart);
#ifdef PUSHRACK_APP
		std::copy(o.name, o.name + sizeof(name), name);
#endif
	}
	/// One slice as its own sound (for export).
	void extractSlice(int k, Sample& out) const {
		out.clear();
		out.rate = rate;
		if (k < 0 || k >= kSlices || sliceStart[k] < 0)
			return;
		int a = sliceStart[k], b = sliceEnd(k);
		out.frames = std::max(0, b - a);
		out.ensureCapacity(out.frames);
		std::copy_n(data.begin() + static_cast<size_t>(a) * 2, static_cast<size_t>(out.frames) * 2, out.data.begin());
	}
	/// Slices and loudness per pad. With autoSlice, the pads land on the
	/// transients (up to 32 onsets, at least 60 ms apart); otherwise, or when
	/// fewer than two onsets stand out, 32 equal parts.
	void analyse() {
		std::memset(energy, 0, sizeof(energy));
		for (int& s : sliceStart)
			s = -1;
		if (frames <= 0)
			return;
		bool done = false;
		if (autoSlice)
			done = sliceOnTransients();
		if (!done)
			for (int s = 0; s < kSlices; s++)
				sliceStart[s] = static_cast<int>(static_cast<int64_t>(frames) * s / kSlices);
		float peak = 1e-6f;
		for (int s = 0; s < kSlices; s++) {
			if (sliceStart[s] < 0)
				continue;
			int a = sliceStart[s], b = sliceEnd(s);
			double acc = 0.0;
			for (int i = a; i < b; i++) {
				float l = data[i * 2], r = data[i * 2 + 1];
				acc += l * l + r * r;
			}
			energy[s] = b > a ? std::sqrt(static_cast<float>(acc / (2.0 * (b - a)))) : 0.f;
			peak = std::max(peak, energy[s]);
		}
		for (float& e : energy)
			e /= peak;
	}

	bool sliceOnTransients() {
		// Loudness envelope in 5 ms hops, onset = rise against the recent past.
		int hop = std::max(32, static_cast<int>(rate * 0.005f));
		int n = frames / hop;
		if (n < 8)
			return false;
		std::vector<float> env(n);
		for (int h = 0; h < n; h++) {
			double acc = 0.0;
			for (int i = h * hop; i < (h + 1) * hop; i++)
				acc += data[i * 2] * data[i * 2] + data[i * 2 + 1] * data[i * 2 + 1];
			env[h] = std::sqrt(static_cast<float>(acc / (2.0 * hop)));
		}
		std::vector<float> onset(n, 0.f);
		return cutsFrom(env.data(), onset.data(), n, hop, frames, sliceStart);
	}
	/// Where to cut, from the loudness `env` of its `n` hops of `hop` frames; `onset`: as many zeros. False: fewer than two
	/// onsets stand out, `start` as it was. Nothing allocated.
	static bool cutsFrom(const float* env, float* onset, int n, int hop, int frames, int* start) {
		float maxOnset = 0.f;
		for (int h = 2; h < n; h++) {
			float past = std::max(env[h - 1], env[h - 2]);
			onset[h] = std::max(0.f, env[h] - past * 1.15f);
			maxOnset = std::max(maxOnset, onset[h]);
		}
		if (maxOnset <= 1e-4f)
			return false;
		int minGap = std::max(1, static_cast<int>(0.06f / 0.005f));  // 60 ms
		int picks[kSlices * 4 + 1];
		int count = 0;
		for (int h = 2; h < n && count < kSlices * 4; h++) {
			if (onset[h] < maxOnset * 0.12f)
				continue;
			bool localMax = true;
			for (int j = std::max(0, h - 2); j <= std::min(n - 1, h + 2); j++)
				if (onset[j] > onset[h])
					localMax = false;
			if (!localMax)
				continue;
			if (count > 0 && h - picks[count - 1] < minGap) {
				if (onset[h] > onset[picks[count - 1]])
					picks[count - 1] = h;
				continue;
			}
			picks[count++] = h;
		}
		if (count < 2)
			return false;
		if (count > kSlices) {
			// Keep the strongest 32, in time order.
			std::sort(picks, picks + count, [&](int a, int b) { return onset[a] > onset[b]; });
			count = kSlices;
			std::sort(picks, picks + count);
		}
		// The first pad always plays from the very start.
		if (picks[0] > minGap) {
			std::copy_backward(picks, picks + count, picks + count + 1);
			picks[0] = 0;
			count++;
		}
		if (count > kSlices)
			count = kSlices;
		for (int k = 0; k < count; k++)
			start[k] = std::min(frames - 1, picks[k] * hop);
		return true;
	}
	/// Linear-interpolated stereo read; silent outside the sound.
	void read(double pos, float& l, float& r) const {
		if (pos < 0.0 || pos >= frames - 1 || frames < 2) {
			l = r = 0.f;
			return;
		}
		int i = static_cast<int>(pos);
		float t = static_cast<float>(pos - i);
		const float* p = &data[static_cast<size_t>(i) * 2];
		l = p[0] + (p[2] - p[0]) * t;
		r = p[1] + (p[3] - p[1]) * t;
	}
};

// --- minimal WAV I/O (PCM 8/16/24/32 and float 32, 1 or 2 channels) -------
struct WavIO {
	static uint32_t u32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<uint32_t>(p[3]) << 24); }
	static uint16_t u16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }

	static bool read(const std::string& path, Sample& out, float maxSeconds = kMaxSeconds) {
		std::ifstream f(std::filesystem::u8path(path), std::ios::binary);  // (corr 2212) Rack's paths are UTF-8: accents
		if (!f)
			return false;
		std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		if (!parse(bytes, out, maxSeconds))
			return false;
		out.analyse();
		return true;
	}
	/// (2026-11-04, FORÊT's samples) The bytes of a WAV file into `out`, at
	/// most `maxSeconds` of it, without the slices (read() adds them).
	static bool parse(const std::vector<uint8_t>& bytes, Sample& out, float maxSeconds) {
		if (bytes.size() < 12 || std::memcmp(&bytes[0], "RIFF", 4) != 0 || std::memcmp(&bytes[8], "WAVE", 4) != 0)
			return false;
		size_t pos = 12;
		int format = 0, channels = 0, bits = 0;
		uint32_t rate = 0;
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
				rate = u32(&bytes[pos + 4]);
				bits = u16(&bytes[pos + 14]);
				if (format == 0xFFFE && size >= 26)  // WAVE_FORMAT_EXTENSIBLE: sub-format
					format = u16(&bytes[pos + 24]);
			}
			else if (std::memcmp(id, "data", 4) == 0) {
				pcm = bytes.data() + pos;  // (2026-11-04, fiabilité) an empty chunk at the very end: no index past the end
				pcmSize = size;
			}
			pos += size + (size & 1);
		}
		if (!pcm || channels < 1 || channels > 2 || rate < 1000 || rate > 384000)
			return false;
		int bytesPer = bits / 8;
		if (bytesPer < 1 || bytesPer > 4)
			return false;
		bool isFloat = format == 3;
		if (isFloat && bits != 32)
			return false;
		if (!isFloat && format != 1)
			return false;
		int64_t frames64 = static_cast<int64_t>(pcmSize / (bytesPer * channels));
		int64_t maxFrames = static_cast<int64_t>(maxSeconds * static_cast<double>(rate));
		int frames = static_cast<int>(std::min(frames64, maxFrames));
		out.rate = static_cast<float>(rate);
		out.frames = frames;
		out.ensureCapacity(frames);
		for (int i = 0; i < frames; i++) {
			for (int c = 0; c < 2; c++) {
				int sc = std::min(c, channels - 1);
				const uint8_t* p = pcm + (static_cast<size_t>(i) * channels + sc) * bytesPer;
				float v = 0.f;
				if (isFloat) {
					float fv;
					std::memcpy(&fv, p, 4);
					v = std::isfinite(fv) ? fv : 0.f;  // (corr 2212) a NaN in a file muted CONV
				}
				else if (bytesPer == 1)
					v = (p[0] - 128) / 128.f;
				else if (bytesPer == 2)
					v = static_cast<int16_t>(u16(p)) / 32768.f;
				else if (bytesPer == 3)
					v = static_cast<int32_t>((p[0] << 8) | (p[1] << 16) | (static_cast<uint32_t>(p[2]) << 24)) / 2147483648.f;
				else
					v = static_cast<int32_t>(u32(p)) / 2147483648.f;
				out.data[static_cast<size_t>(i) * 2 + c] = v;
			}
		}
		return true;
	}

	static bool write(const std::string& path, const Sample& s) {
		std::ofstream f(std::filesystem::u8path(path), std::ios::binary);  // (corr 2212)
		if (!f)
			return false;
		auto w32 = [&](uint32_t v) { uint8_t b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}; f.write(reinterpret_cast<char*>(b), 4); };
		auto w16 = [&](uint16_t v) { uint8_t b[2] = {uint8_t(v), uint8_t(v >> 8)}; f.write(reinterpret_cast<char*>(b), 2); };
		uint32_t dataBytes = static_cast<uint32_t>(s.frames) * 2 * 4;
		f.write("RIFF", 4);
		w32(36 + dataBytes);
		f.write("WAVE", 4);
		f.write("fmt ", 4);
		w32(16);
		w16(3);  // IEEE float
		w16(2);
		w32(static_cast<uint32_t>(s.rate));
		w32(static_cast<uint32_t>(s.rate) * 8);
		w16(8);
		w16(32);
		f.write("data", 4);
		w32(dataBytes);
		f.write(reinterpret_cast<const char*>(s.data.data()), dataBytes);
		return static_cast<bool>(f);
	}
};

// --- minimal AIFF / AIFC reader (2026-11-04, FORÊT's samples) ---------------
// AIFF: PCM 8/16/24/32 bits, big-endian, 1 or 2 channels, the rate in the
// 80-bit extended of COMM. AIFC: 'NONE' (big-endian PCM), 'sowt' (the same,
// little-endian), 'fl32' / 'FL32' (float 32, big-endian). Anything else: false.
struct AiffIO {
	static uint32_t be32(const uint8_t* p) { return (static_cast<uint32_t>(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }
	static uint16_t be16(const uint8_t* p) { return static_cast<uint16_t>((p[0] << 8) | p[1]); }
	/// The 80-bit IEEE extended of COMM's sample rate.
	static double extended(const uint8_t* p) {
		int expon = ((p[0] & 0x7F) << 8) | p[1];
		uint64_t mant = 0;
		for (int i = 0; i < 8; i++)
			mant = (mant << 8) | p[2 + i];
		if (expon == 0 && mant == 0)
			return 0.0;
		double f = std::ldexp(static_cast<double>(mant), expon - 16383 - 63);
		return (p[0] & 0x80) ? -f : f;
	}
	/// (lot 1212 graine3) What the chunks say: the one reader of the house's AIFF
	/// (GRAINE's bank reads through it too, graine::readAiff). Any count of
	/// channels here (parse() takes 1 or 2, GRAINE the first two).
	struct Info {
		int channels = 0, bits = 0, bytesPer = 0;
		int64_t commFrames = 0;  // COMM's count (the data may hold fewer)
		double rate = 0.0;
		bool little = false, isFloat = false;
		const uint8_t* pcm = nullptr;
		size_t pcmSize = 0;
		int64_t frames() const { return bytesPer > 0 && channels > 0 ? static_cast<int64_t>(pcmSize / (static_cast<size_t>(bytesPer) * channels)) : 0; }
	};
	static bool header(const std::vector<uint8_t>& bytes, Info& in) {
		in = Info();
		if (bytes.size() < 12 || std::memcmp(&bytes[0], "FORM", 4) != 0)
			return false;
		bool aifc = std::memcmp(&bytes[8], "AIFC", 4) == 0;
		if (!aifc && std::memcmp(&bytes[8], "AIFF", 4) != 0)
			return false;
		int channels = 0, bits = 0;
		double rate = 0.0;
		bool little = false, isFloat = false, haveComm = false;
		const uint8_t* pcm = nullptr;
		size_t pcmSize = 0;
		size_t pos = 12;
		while (pos + 8 <= bytes.size()) {
			const uint8_t* id = &bytes[pos];
			uint32_t size = be32(&bytes[pos + 4]);
			pos += 8;
			if (pos + size > bytes.size())
				size = static_cast<uint32_t>(bytes.size() - pos);
			if (std::memcmp(id, "COMM", 4) == 0 && size >= 18) {
				channels = static_cast<int16_t>(be16(&bytes[pos]));
				in.commFrames = be32(&bytes[pos + 2]);
				bits = static_cast<int16_t>(be16(&bytes[pos + 6]));
				rate = extended(&bytes[pos + 8]);
				haveComm = true;
				if (aifc && size >= 22) {
					const uint8_t* c = &bytes[pos + 18];
					if (std::memcmp(c, "sowt", 4) == 0)
						little = true;
					else if (std::memcmp(c, "fl32", 4) == 0 || std::memcmp(c, "FL32", 4) == 0)
						isFloat = true;
					// (2026-11-04, fiabilité) 'twos' (big-endian PCM, as NONE: Logic,
					// Audacity write it) and 'in24' / 'in32' (the same, 24 / 32 bits).
					else if (std::memcmp(c, "in24", 4) == 0)
						bits = 24;
					else if (std::memcmp(c, "in32", 4) == 0)
						bits = 32;
					else if (std::memcmp(c, "NONE", 4) != 0 && std::memcmp(c, "twos", 4) != 0)
						return false;  // a compression it does not read
				}
			}
			else if (std::memcmp(id, "SSND", 4) == 0 && size >= 8) {
				uint32_t offset = be32(&bytes[pos]);
				size_t from = pos + 8 + offset;
				if (from <= pos + size) {
					pcm = bytes.data() + from;  // (2026-11-04, fiabilité) `from` may be the end: no index past it
					pcmSize = pos + size - from;
				}
			}
			pos += size + (size & 1);
		}
		if (!haveComm || !pcm || channels < 1 || !(rate >= 1000.0 && rate <= 384000.0))
			return false;
		if (isFloat && bits != 32)
			return false;
		int bytesPer = (bits + 7) / 8;
		if (bytesPer < 1 || bytesPer > 4)
			return false;
		in.channels = channels;
		in.bits = bits;
		in.bytesPer = bytesPer;
		in.rate = rate;
		in.little = little;
		in.isFloat = isFloat;
		in.pcm = pcm;
		in.pcmSize = pcmSize;
		return true;
	}
	static bool parse(const std::vector<uint8_t>& bytes, Sample& out, float maxSeconds) {
		Info in;
		if (!header(bytes, in) || in.channels > 2)
			return false;
		const int channels = in.channels, bytesPer = in.bytesPer;
		const double rate = in.rate;
		const bool little = in.little, isFloat = in.isFloat;
		const uint8_t* pcm = in.pcm;
		const size_t pcmSize = in.pcmSize;
		int64_t frames64 = static_cast<int64_t>(pcmSize / (static_cast<size_t>(bytesPer) * channels));
		int64_t maxFrames = static_cast<int64_t>(maxSeconds * rate);
		int frames = static_cast<int>(std::min(frames64, maxFrames));
		out.rate = static_cast<float>(rate);
		out.frames = frames;
		out.ensureCapacity(frames);
		uint8_t b[4];
		for (int i = 0; i < frames; i++)
			for (int c = 0; c < 2; c++) {
				int sc = std::min(c, channels - 1);
				const uint8_t* p = pcm + (static_cast<size_t>(i) * channels + sc) * bytesPer;
				// Big-endian, the most significant byte first (sowt: reversed).
				for (int k = 0; k < bytesPer; k++)
					b[k] = little ? p[bytesPer - 1 - k] : p[k];
				float v = 0.f;
				if (isFloat) {
					uint32_t u = be32(b);
					std::memcpy(&v, &u, 4);
				}
				else if (bytesPer == 1)
					v = static_cast<int8_t>(b[0]) / 128.f;
				else if (bytesPer == 2)
					v = static_cast<int16_t>(be16(b)) / 32768.f;
				else if (bytesPer == 3)
					v = static_cast<int32_t>((static_cast<uint32_t>(b[0]) << 24) | (b[1] << 16) | (b[2] << 8)) / 2147483648.f;
				else
					v = static_cast<int32_t>(be32(b)) / 2147483648.f;
				out.data[static_cast<size_t>(i) * 2 + c] = std::isfinite(v) ? v : 0.f;
			}
		return true;
	}
};

/// A WAV or an AIFF / AIFC, by its first bytes (2026-11-04, FORÊT's samples):
/// the bytes into `out` (interleaved stereo, a mono file on both sides), at
/// most `maxSeconds`, without the slices. False: unreadable.
inline bool parseAudio(const std::vector<uint8_t>& bytes, Sample& out, float maxSeconds) {
	if (bytes.size() >= 4 && std::memcmp(&bytes[0], "FORM", 4) == 0)
		return AiffIO::parse(bytes, out, maxSeconds);
	return WavIO::parse(bytes, out, maxSeconds);
}

}  // namespace grain
