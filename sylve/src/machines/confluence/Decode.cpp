// CONFLUENCE: a file whole in memory, at the engine's rate, 16 bits under its own peak.
#include "Codecs.hpp"
#include "Library.hpp"
#include "../../../app/engine/SoundFile.hpp"
#include <algorithm>
#include <new>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#elif defined(__APPLE__)
#include <AudioToolbox/AudioToolbox.h>
#endif

namespace confluence {

using bytes::In;

// ---------------------------------------------------------------- what it is

Kind kindOf(In& in, const std::string& path) {
	uint8_t h[64] = {};
	int64_t at = 0;
	size_t n = in.at(0, h, sizeof(h));
	for (int k = 0; k < 4 && n >= 10 && !std::memcmp(h, "ID3", 3); k++) {  // tags first: some put them before a FLAC, or twice
		at += 10 + int64_t(bytes::sync32(h + 6)) + (h[5] & 16 ? 10 : 0);
		std::memset(h, 0, sizeof(h));
		n = in.at(at, h, sizeof(h));
	}
	if (n >= 12 && (bytes::is(h, "RIFF") || bytes::is(h, "RF64") || bytes::is(h, "BW64")) && bytes::is(h + 8, "WAVE")) return Kind::WAV;
	if (n >= 12 && bytes::is(h, "FORM") && (bytes::is(h + 8, "AIFF") || bytes::is(h + 8, "AIFC"))) return Kind::AIFF;
	if (n >= 4 && bytes::is(h, "fLaC")) return Kind::FLAC;
	if (n >= 36 && bytes::is(h, "OggS")) {
		const uint8_t* p = h + 27 + h[26];
		if (h[26] <= 20 && !std::memcmp(p, "\x7f" "FLAC", 5)) return Kind::OGG_FLAC;
		if (h[26] <= 20 && !std::memcmp(p, "OpusHead", 8)) return Kind::OGG_OPUS;
		return Kind::OGG_VORBIS;
	}
	if (n >= 12 && bytes::is(h + 4, "ftyp")) return Kind::MP4;
	if (n >= 4 && h[0] == 0xFF && (h[1] & 0xF6) == 0xF0) return Kind::AAC;  // ADTS
	const std::string e = bytes::extension(path);
	if (n >= 4 && h[0] == 0xFF && (h[1] & 0xE0) == 0xE0) return Kind::MP3;
	return e == "mp3" ? Kind::MP3 : e == "aac" ? Kind::AAC : e == "m4a" ? Kind::MP4 : Kind::NONE;
}

bool canRead(const std::string& path) {
	const std::string e = bytes::extension(path);
	for (const char* k : {"mp3", "wav", "flac", "aif", "aiff", "aifc", "ogg", "oga", "m4a", "aac", "wave"})
		if (e == k) return bytes::fileName(path).compare(0, 2, "._") != 0;  // what a Mac leaves on a key is no music
	return false;
}

// ---------------------------------------------------------------- WAV, AIFF

namespace {

struct Pcm : Source {
	In in;
	int64_t from = 0, at = 0;
	int size = 0;  // bytes of a sample
	bool real = false, big = false, half = false;  // floats; the high byte first; 8 bits around 128
	std::vector<uint8_t> b;
	explicit Pcm(const std::string& path) : in(path) {}
	float one(const uint8_t* p) const {
		uint8_t t[8];
		if (big) {
			for (int k = 0; k < size; k++) t[k] = p[size - 1 - k];
			p = t;
		}
		if (real) {
			double d;
			float f;
			if (size == 8) std::memcpy(&d, p, 8);
			else std::memcpy(&f, p, 4), d = double(f);
			return std::isfinite(d) ? float(d) : 0.f;
		}
		switch (size) {
			case 1: return half ? (p[0] - 128) / 128.f : int8_t(p[0]) / 128.f;
			case 2: return int16_t(bytes::le16(p)) / 32768.f;
			case 3: return float(int32_t((uint32_t(p[0]) << 8) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 24)) / 2147483648.0);
			default: return float(int32_t(bytes::le32(p)) / 2147483648.0);
		}
	}
	int read(float* out, int n) override {
		const int step = size * channels, right = channels > 1 ? size : 0;
		n = int(std::min<int64_t>(n, frames - at));
		if (n <= 0) return 0;
		b.resize(size_t(n) * size_t(step));
		const int got = int(in.at(from + at * step, b.data(), b.size()) / size_t(step));
		for (int i = 0; i < got; i++) out[2 * i] = one(&b[size_t(i) * size_t(step)]), out[2 * i + 1] = one(&b[size_t(i) * size_t(step) + size_t(right)]);
		at += got;
		return got;
	}
};

}  // namespace

std::unique_ptr<Source> openPcm(const std::string& path, Kind k, std::string& why) {
	std::unique_ptr<Pcm> s(new Pcm(path));
	const bool aiff = k == Kind::AIFF;
	uint8_t h[64];
	int64_t at = 12, bytesIn = 0, wide = 0;
	int format = 1, bits = 0;
	double rate = 0.0;
	while (at + 8 <= s->in.size && s->in.at(at, h, 8) == 8) {
		uint8_t id[4];
		std::memcpy(id, h, 4);
		int64_t size = aiff ? bytes::be32(h + 4) : bytes::le32(h + 4);
		at += 8;
		if (!aiff && bytes::is(id, "data") && size == int64_t(0xFFFFFFFF) && wide > 0) size = wide;
		if (!aiff && bytes::is(id, "data") && size == 0 && !s->from) size = s->in.size - at;  // never closed: the recorder stopped short
		size = std::min(size, s->in.size - at);
		std::memset(h, 0, sizeof(h));
		const size_t n = s->in.at(at, h, size_t(std::min<int64_t>(size, sizeof(h))));
		if (!aiff && bytes::is(id, "ds64") && n >= 16) wide = int64_t(bytes::le64(h + 8));
		else if (!aiff && bytes::is(id, "fmt ") && n >= 16) {
			format = bytes::le16(h), s->channels = bytes::le16(h + 2), rate = bytes::le32(h + 4), bits = bytes::le16(h + 14);
			if (format == 0xFFFE && n >= 26) format = bytes::le16(h + 24);
			s->real = format == 3;
		}
		else if (!aiff && bytes::is(id, "data") && !s->from) s->from = at, bytesIn = size;
		else if (aiff && bytes::is(id, "COMM") && n >= 18) {
			s->channels = int16_t(bytes::be16(h)), bits = int16_t(bytes::be16(h + 6)), rate = bytes::extended(h + 8), s->big = true;
			if (n >= 22) {
				const uint8_t* c = h + 18;
				if (bytes::is(c, "sowt")) s->big = false;
				else if (bytes::is(c, "fl32") || bytes::is(c, "FL32") || bytes::is(c, "fl64") || bytes::is(c, "FL64")) s->real = true;
				else if (bytes::is(c, "in24")) bits = 24;
				else if (bytes::is(c, "in32")) bits = 32;
				else if (!bytes::is(c, "NONE") && !bytes::is(c, "twos")) format = 0;
			}
		}
		else if (aiff && bytes::is(id, "SSND") && n >= 8 && !s->from) {
			const int64_t skip = std::min<int64_t>(size, 8 + int64_t(bytes::be32(h)));
			s->from = at + skip, bytesIn = size - skip;
		}
		at += size + (size & 1);
	}
	if (!aiff && format == 0x55 && s->from) {  // an MP3 in a WAV's clothes
		std::unique_ptr<Source> m = openMp3(s->in.part(s->from, bytesIn, int64_t(1) << 30));
		if (m) return m;
	}
	s->size = (bits + 7) / 8, s->half = !aiff && s->size == 1;
	if (!s->from || s->channels < 1 || s->channels > 64 || !(rate >= 1000.0 && rate <= 768000.0)) return why = "no sound in it", nullptr;
	if ((format != 1 && format != 3) || s->size < 1 || (s->real ? s->size != 4 && s->size != 8 : s->size > 4))
		return why = aiff ? "a kind of AIFF that is not readable" : "a kind of WAV that is not readable", nullptr;
	s->rate = int(std::lround(rate)), s->frames = bytesIn / (int64_t(s->size) * s->channels), s->plain = !s->real && s->size <= 2;
	return s;
}

// ---------------------------------------------------------------- the system's own (AAC, ALAC)

#ifdef _WIN32
namespace {

/// Media Foundation, asked for by name: a Windows without it (the N editions) says so instead of not starting.
struct System : Source {
	typedef HRESULT(WINAPI* Startup)(ULONG, DWORD);
	typedef HRESULT(WINAPI* Shutdown)();
	typedef HRESULT(WINAPI* MakeType)(IMFMediaType**);
	typedef HRESULT(WINAPI* MakeReader)(LPCWSTR, IMFAttributes*, IMFSourceReader**);
	Shutdown shutdown = nullptr;
	IMFSourceReader* reader = nullptr;
	bool com = false, started = false, over = false;
	std::vector<float> left;  // decoded and not given yet
	size_t given = 0;
	int64_t skip = 0, last = -1;  // frames an encoder put before the sound, frames of the sound
	~System() override {
		if (reader) reader->Release();
		if (started) shutdown();
		if (com) CoUninitialize();
	}
	bool open(const std::string& path, std::string& why) {
		static const HMODULE plat = LoadLibraryW(L"mfplat.dll"), rw = LoadLibraryW(L"mfreadwrite.dll");
		if (!plat || !rw) return why = "this Windows cannot read AAC (Media Feature Pack)", false;
		const Startup startup = reinterpret_cast<Startup>(reinterpret_cast<void*>(GetProcAddress(plat, "MFStartup")));
		shutdown = reinterpret_cast<Shutdown>(reinterpret_cast<void*>(GetProcAddress(plat, "MFShutdown")));
		const MakeType makeType = reinterpret_cast<MakeType>(reinterpret_cast<void*>(GetProcAddress(plat, "MFCreateMediaType")));
		const MakeReader makeReader = reinterpret_cast<MakeReader>(reinterpret_cast<void*>(GetProcAddress(rw, "MFCreateSourceReaderFromURL")));
		if (!startup || !shutdown || !makeType || !makeReader) return why = "this Windows cannot read AAC", false;
		com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
		if (FAILED(startup(MF_VERSION, MFSTARTUP_LITE))) return why = "this Windows cannot read AAC", false;
		started = true;
		std::wstring w = std::filesystem::u8path(path).wstring();
		for (wchar_t& c : w)
			if (c == L'/') c = L'\\';
		why = "damaged, or not music";
		if (FAILED(makeReader(w.c_str(), nullptr, &reader))) return false;
		const DWORD all = DWORD(MF_SOURCE_READER_ALL_STREAMS), sound = DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM);
		reader->SetStreamSelection(all, FALSE);
		if (FAILED(reader->SetStreamSelection(sound, TRUE))) return false;
		IMFMediaType* t = nullptr;
		if (FAILED(makeType(&t))) return false;
		t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
		t->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_Float);
		const HRESULT set = reader->SetCurrentMediaType(sound, nullptr, t);
		t->Release();
		if (FAILED(set) || FAILED(reader->GetCurrentMediaType(sound, &t))) return false;
		UINT32 ch = 0, hz = 0;
		t->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch), t->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &hz);
		t->Release();
		rate = int(hz), channels = int(ch);
		PROPVARIANT v;
		PropVariantInit(&v);
		if (SUCCEEDED(reader->GetPresentationAttribute(DWORD(MF_SOURCE_READER_MEDIASOURCE), MF_PD_DURATION, &v)) && v.vt == VT_UI8)
			frames = int64_t(double(v.uhVal.QuadPart) * 1e-7 * rate + 0.5);
		PropVariantClear(&v);
		if (rate < 1000 || channels < 1) return false;
		In in(path);  // Media Foundation gives the silence of the encoder too
		double before = 0.0, length = 0.0;
		mp4Trim(in, before, length);
		skip = before < 0.0 ? int64_t(-before) : std::llround(before * rate);
		last = length < 0.0 ? int64_t(-length) : length > 0.0 ? std::llround(length * rate) : -1;
		if (last > 0 && frames > 0 && last < frames / 2) last = -1;  // an edit that is not one of these
		if (last > 0) frames = last;
		return true;
	}
	int read(float* out, int n) override {
		int done = 0;
		while (done < n) {
			if (given < left.size()) {
				const size_t m = std::min(left.size() - given, size_t(n - done) * 2);
				std::copy(left.begin() + std::ptrdiff_t(given), left.begin() + std::ptrdiff_t(given + m), out + 2 * done);
				given += m, done += int(m / 2);
				continue;
			}
			if (over) break;
			DWORD flags = 0;
			IMFSample* s = nullptr;
			if (FAILED(reader->ReadSample(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &flags, nullptr, &s)) || (flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR))) over = true;
			if (!s) continue;
			IMFMediaBuffer* b = nullptr;
			BYTE* p = nullptr;
			DWORD size = 0;
			if (SUCCEEDED(s->ConvertToContiguousBuffer(&b)) && SUCCEEDED(b->Lock(&p, nullptr, &size))) {
				const size_t m = size / (sizeof(float) * size_t(channels));
				left.resize(2 * m), given = 0;
				const float* f = reinterpret_cast<const float*>(p);
				for (size_t i = 0; i < m; i++) {
					const float x = f[i * size_t(channels)], y = f[i * size_t(channels) + (channels > 1 ? 1 : 0)];
					left[2 * i] = std::isfinite(x) ? x : 0.f, left[2 * i + 1] = std::isfinite(y) ? y : 0.f;
				}
				b->Unlock();
				const int64_t gone = std::min<int64_t>(skip, int64_t(m));
				given = size_t(2 * gone), skip -= gone;
				if (last >= 0) {
					const int64_t keep = std::min<int64_t>(last, int64_t(m) - gone);
					left.resize(size_t(2 * (gone + keep))), last -= keep, over |= last == 0;
				}
			}
			if (b) b->Release();
			s->Release();
		}
		return done;
	}
};

}  // namespace
std::unique_ptr<Source> openSystem(const std::string& path, std::string& why) {
	std::unique_ptr<System> s(new System);
	if (!s->open(path, why)) return nullptr;
	return s;
}
#elif defined(__APPLE__)
namespace {

struct System : Source {
	ExtAudioFileRef file = nullptr;
	~System() override { if (file) ExtAudioFileDispose(file); }
	bool open(const std::string& path) {
		CFURLRef url = CFURLCreateFromFileSystemRepresentation(nullptr, reinterpret_cast<const UInt8*>(path.data()), CFIndex(path.size()), false);
		if (!url) return false;
		const OSStatus got = ExtAudioFileOpenURL(url, &file);
		CFRelease(url);
		if (got != noErr) return false;
		AudioStreamBasicDescription is = {}, want = {};
		UInt32 n = sizeof(is);
		if (ExtAudioFileGetProperty(file, kExtAudioFileProperty_FileDataFormat, &n, &is) != noErr) return false;
		rate = int(std::lround(is.mSampleRate)), channels = 2;
		want.mSampleRate = is.mSampleRate, want.mFormatID = kAudioFormatLinearPCM;
		want.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked | kAudioFormatFlagsNativeEndian;
		want.mChannelsPerFrame = 2, want.mBitsPerChannel = 32, want.mFramesPerPacket = 1, want.mBytesPerFrame = want.mBytesPerPacket = 8;
		if (ExtAudioFileSetProperty(file, kExtAudioFileProperty_ClientDataFormat, sizeof(want), &want) != noErr) return false;
		SInt64 length = 0;
		n = sizeof(length);
		if (ExtAudioFileGetProperty(file, kExtAudioFileProperty_FileLengthFrames, &n, &length) == noErr && length > 0) frames = length;
		return rate >= 1000;
	}
	int read(float* out, int n) override {
		AudioBufferList b;
		b.mNumberBuffers = 1, b.mBuffers[0].mNumberChannels = 2, b.mBuffers[0].mDataByteSize = UInt32(n) * 8, b.mBuffers[0].mData = out;
		UInt32 got = UInt32(n);
		return ExtAudioFileRead(file, &got, &b) == noErr ? int(got) : 0;
	}
};

}  // namespace
std::unique_ptr<Source> openSystem(const std::string& path, std::string& why) {
	std::unique_ptr<System> s(new System);
	if (!s->open(path)) return why = "damaged, or not music", nullptr;
	return s;
}
#else
std::unique_ptr<Source> openSystem(const std::string&, std::string& why) { return why = "AAC is not readable here", nullptr; }
#endif

std::unique_ptr<Source> openSource(const std::string& path, std::string& why) {
	Kind k;
	{
		In in(path);
		if (!in) return why = "not found", nullptr;
		if (in.size <= 0) return why = "empty", nullptr;
		k = kindOf(in, path);
	}
	std::unique_ptr<Source> s;
	why.clear();
	switch (k) {
		case Kind::WAV:
		case Kind::AIFF: return openPcm(path, k, why);
		case Kind::MP4:
		case Kind::AAC: return openSystem(path, why);
		case Kind::FLAC:
		case Kind::OGG_FLAC: s = openFlac(path); break;
		case Kind::MP3:
		case Kind::OGG_VORBIS: {
			In in(path);
			std::vector<uint8_t> all = in.part(0, in.size, int64_t(1) << 30);
			s = k == Kind::MP3 ? openMp3(std::move(all)) : openVorbis(std::move(all));
			break;
		}
		case Kind::OGG_OPUS: return why = "Opus is not readable", nullptr;
		default: return why = "not a music file", nullptr;
	}
	if (!s) why = "damaged, or not music";
	return s;
}

// ---------------------------------------------------------------- whole, for a deck

namespace {

/// 16 bits from floats that come by pieces, the peak known only at the end: each piece has a
/// scale of its own, and all of them take the file's when it is known.
struct Bits {
	static constexpr int kPiece = 32768;  // frames
	std::vector<int16_t>& to;
	std::vector<float> scale;
	float top = 0.f;
	bool plain;
	Bits(std::vector<int16_t>& v, bool p) : to(v), plain(p) {}
	void add(const float* x, int frames) {  // whole pieces, but the last
		float p = 0.f;
		for (int i = 0; i < 2 * frames; i++) p = std::max(p, std::fabs(x[i]));
		top = std::max(top, p);
		const float s = plain ? 1.f / 32768.f : std::max(p, 1e-6f) / 32767.f, g = 1.f / s;
		const size_t at = to.size();
		to.resize(at + size_t(frames) * 2);
		int16_t* d = &to[at];
		for (int i = 0; i < 2 * frames; i++) d[i] = int16_t(std::lrintf(std::min(32767.f, std::max(-32768.f, x[i] * g))));
		scale.push_back(s);
	}
	float finish() {
		if (plain || top <= 1e-6f) return 1.f / 32768.f;
		const float all = top / 32767.f;
		for (size_t p = 0; p < scale.size(); p++) {
			const float r = scale[p] / all;
			if (r >= 0.99999f) continue;
			const size_t a = p * 2 * kPiece, z = std::min(to.size(), a + 2 * kPiece);
			for (size_t i = a; i < z; i++) to[i] = int16_t(std::lrintf(to[i] * r));
		}
		return all;
	}
};

inline float dot(const float* a, const float* b, int n) {
	float s[8] = {};
	int k = 0;
	for (; k + 8 <= n; k += 8)
		for (int j = 0; j < 8; j++) s[j] += a[k + j] * b[k + j];
	float r = ((s[0] + s[4]) + (s[1] + s[5])) + ((s[2] + s[6]) + (s[3] + s[7]));
	for (; k < n; k++) r += a[k] * b[k];
	return r;
}

constexpr double kMostSeconds = 4 * 3600.0;

}  // namespace

bool decodeFile(const std::string& path, float rate, Track& out, std::string& why, const std::atomic<bool>* stop, double longest) {
	auto no = [&](const char* w) {
		why = w;
		out.frames = 0;
		std::vector<int16_t>().swap(out.pcm);
		return false;
	};
	out.wave.clear(), out.pcm.clear(), out.frames = 0;
	std::unique_ptr<Source> s;
	try {
		s = openSource(path, why);
		if (!s) return no(std::string(why.empty() ? "damaged, or not music" : why).c_str());
		const int64_t to = std::llround(rate);
		if (to < 1000) return no("no rate asked");
		if (longest <= 0.0 && s->frames > 0 && double(s->frames) / s->rate > kMostSeconds) return no("longer than 4 hours");
		const double seconds = longest > 0.0 ? std::min(longest, kMostSeconds) : kMostSeconds;
		const bool same = s->rate == to;
		const double ratio = double(to) / s->rate;
		constexpr int kPart = Bits::kPiece;
		std::vector<float> part(size_t(kPart) * 2);
		if (s->frames > 0) out.pcm.reserve(size_t(std::min<double>(double(s->frames) * ratio + 4096.0, seconds * double(to) + (longest > 0.0 ? 2.0 * kPart * (ratio + 1.0) : 0.0))) * 2);
		Bits bits(out.pcm, same && s->plain);
		float peak = 0.f;
		int64_t from = 0;  // frames of the file
		bool over = false;
		auto more = [&](float* x, int n) {  // n frames unless the file ends
			int got = 0;
			while (got < n && !over) {
				const int g = s->read(x + 2 * got, n - got);
				if (g <= 0) over = true;
				else got += g;
			}
			for (int i = 0; i < 2 * got; i++) peak = std::max(peak, std::fabs(x[i]));
			from += got;
			return got;
		};
		auto enough = [&] { return stop && stop->load(std::memory_order_relaxed); };
		const int64_t most = int64_t(seconds * s->rate);
		if (same) {
			while (!over && from < most) {
				if (enough()) return no("given up");
				const int n = more(part.data(), kPart);
				if (n) bits.add(part.data(), n);
			}
			out.frames = from;
		}
		else {
			const appeng::sound::Rate r(s->rate, to);
			const int taps = 2 * r.side;
			std::vector<float> l(size_t(taps), 0.f), h(size_t(taps), 0.f), piece(size_t(kPart) * 2);  // the file from the frame w0 on, a side in each
			int64_t w0 = -taps, i = 0, end = -1;
			int filled = 0;
			while (end < 0 || i < end) {
				if (enough()) return no("given up");
				const int64_t c = i * r.down / r.up, a = c - r.side + 1;
				const int64_t gone = std::min<int64_t>(int64_t(l.size()), std::max<int64_t>(0, a - w0));
				l.erase(l.begin(), l.begin() + std::ptrdiff_t(gone)), h.erase(h.begin(), h.begin() + std::ptrdiff_t(gone)), w0 += gone;
				const int n = over || from >= most ? 0 : more(part.data(), kPart);
				if (n < kPart && end < 0) end = (from * r.up + r.down - 1) / r.down;
				const size_t was = l.size();
				l.resize(was + size_t(kPart), 0.f), h.resize(was + size_t(kPart), 0.f);
				for (int k = 0; k < n; k++) l[was + size_t(k)] = part[size_t(2 * k)], h[was + size_t(k)] = part[size_t(2 * k + 1)];
				const int64_t have = w0 + int64_t(l.size());
				for (; end < 0 || i < end; i++) {
					const int64_t m = i * r.down, at = m / r.up - r.side + 1;
					if (at + taps > have) break;
					const float* t = &r.table[size_t((m % r.up) * r.phases / r.up) * size_t(taps)];
					piece[size_t(2 * filled)] = dot(t, &l[size_t(at - w0)], taps), piece[size_t(2 * filled + 1)] = dot(t, &h[size_t(at - w0)], taps);
					if (++filled == kPart) bits.add(piece.data(), filled), filled = 0;
				}
			}
			if (filled) bits.add(piece.data(), filled);
			out.frames = int64_t(out.pcm.size() / 2);
		}
		if (out.frames <= 0 || from <= 0) return no("no sound in it");
		out.scale = bits.finish();
		out.rate = float(to);
		out.facts.path = path;
		out.facts.seconds = float(double(from) / s->rate), out.facts.fileRate = s->rate, out.facts.peak = peak;
	}
	catch (std::bad_alloc&) { s.reset(); return no("too big for the memory left"); }
	catch (std::exception&) { s.reset(); return no("damaged, or not music"); }
	why.clear();
	return true;
}

}  // namespace confluence
