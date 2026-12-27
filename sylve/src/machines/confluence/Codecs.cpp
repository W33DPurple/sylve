// The three decoders of dep/audio, each behind a Source. Nothing of theirs is seen elsewhere.
#include "Codecs.hpp"
#include <algorithm>
#include <climits>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#ifndef __clang__
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#pragma GCC diagnostic ignored "-Wclobbered"
#endif
#endif
#define DRMP3_API static
#define DRMP3_PRIVATE static
#define DR_MP3_FLOAT_OUTPUT
#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#include "../../../dep/audio/dr_mp3.h"
#define DRFLAC_API static
#define DRFLAC_PRIVATE static
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_CRC
#define DR_FLAC_IMPLEMENTATION
#include "../../../dep/audio/dr_flac.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_INTEGER_CONVERSION
#include "../../../dep/audio/stb_vorbis.c"
#undef L
#undef R
#undef C
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace confluence {
namespace {

/// Any count of channels to two: the first two, or the only one twice.
inline void toTwo(const float* in, int channels, int n, float* out) {
	for (int i = 0; i < n; i++) {
		const float a = in[i * channels], b = in[i * channels + (channels > 1 ? 1 : 0)];
		out[2 * i] = std::isfinite(a) ? a : 0.f, out[2 * i + 1] = std::isfinite(b) ? b : 0.f;
	}
}

struct Mp3 : Source {
	std::vector<uint8_t> file;
	std::vector<float> b;
	drmp3 d;
	bool open = false;
	~Mp3() override { if (open) drmp3_uninit(&d); }
	int read(float* out, int n) override {
		b.resize(size_t(n) * size_t(channels));
		const int got = int(drmp3_read_pcm_frames_f32(&d, drmp3_uint64(n), b.data()));
		toTwo(b.data(), channels, got, out);
		return got;
	}
};

struct Flac : Source {
	bytes::In in;
	drflac* d = nullptr;
	std::vector<float> b;
	explicit Flac(const std::string& path) : in(path) {}
	~Flac() override { if (d) drflac_close(d); }
	int read(float* out, int n) override {
		b.resize(size_t(n) * size_t(channels));
		const int got = int(drflac_read_pcm_frames_f32(d, drflac_uint64(n), b.data()));
		toTwo(b.data(), channels, got, out);
		return got;
	}
	static size_t onRead(void* u, void* to, size_t n) { return std::fread(to, 1, n, static_cast<Flac*>(u)->in.f); }
	static drflac_bool32 onSeek(void* u, int by, drflac_seek_origin from) {
		return bytes::seek(static_cast<Flac*>(u)->in.f, by, from == DRFLAC_SEEK_SET ? SEEK_SET : from == DRFLAC_SEEK_CUR ? SEEK_CUR : SEEK_END) == 0;
	}
	static drflac_bool32 onTell(void* u, drflac_int64* at) { return *at = bytes::tell(static_cast<Flac*>(u)->in.f), DRFLAC_TRUE; }
};

struct Vorbis : Source {
	std::vector<uint8_t> file;
	std::vector<float> b;
	stb_vorbis* d = nullptr;
	~Vorbis() override { if (d) stb_vorbis_close(d); }
	int read(float* out, int n) override {
		const int ch = std::min(channels, 2);
		b.resize(size_t(n) * size_t(ch));
		const int got = stb_vorbis_get_samples_float_interleaved(d, ch, b.data(), n * ch);
		toTwo(b.data(), ch, got, out);
		return got;
	}
};

}  // namespace

std::unique_ptr<Source> openMp3(std::vector<uint8_t>&& file) {
	std::unique_ptr<Mp3> s(new Mp3);
	s->file = std::move(file);
	if (!drmp3_init_memory(&s->d, s->file.data(), s->file.size(), nullptr)) return nullptr;
	s->open = true;
	s->rate = int(s->d.sampleRate), s->channels = int(s->d.channels);
	if (s->rate < 1000 || s->channels < 1) return nullptr;
	if (s->d.totalPCMFrameCount != DRMP3_UINT64_MAX) {
		const int64_t cut = int64_t(s->d.delayInPCMFrames) + s->d.paddingInPCMFrames;
		s->frames = std::max<int64_t>(0, int64_t(s->d.totalPCMFrameCount) - cut);
	}
	return s;
}

std::unique_ptr<Source> openFlac(const std::string& path) {
	std::unique_ptr<Flac> s(new Flac(path));
	if (!s->in) return nullptr;
	s->d = drflac_open(Flac::onRead, Flac::onSeek, Flac::onTell, s.get(), nullptr);
	if (!s->d || s->d->channels < 1 || s->d->sampleRate < 1000) return nullptr;
	s->rate = int(s->d->sampleRate), s->channels = int(s->d->channels), s->plain = s->d->bitsPerSample <= 16;
	if (s->d->totalPCMFrameCount > 0) s->frames = int64_t(s->d->totalPCMFrameCount);
	return s;
}

std::unique_ptr<Source> openVorbis(std::vector<uint8_t>&& file) {
	std::unique_ptr<Vorbis> s(new Vorbis);
	s->file = std::move(file);
	if (s->file.size() > size_t(INT_MAX)) return nullptr;
	int error = 0;
	s->d = stb_vorbis_open_memory(s->file.data(), int(s->file.size()), &error, nullptr);
	if (!s->d) return nullptr;
	const stb_vorbis_info i = stb_vorbis_get_info(s->d);
	s->rate = int(i.sample_rate), s->channels = i.channels;
	if (s->rate < 1000 || s->channels < 1) return nullptr;
	const int64_t n = int64_t(stb_vorbis_stream_length_in_samples(s->d));
	if (n > 0 && n < int64_t(0xFFFFFFFF)) s->frames = n;
	return s;
}

}  // namespace confluence
