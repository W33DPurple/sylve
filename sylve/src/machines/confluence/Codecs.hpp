#pragma once
// Every kind of music file, read as two channels of floats from its first sound to its last.
// The formats themselves: dep/audio (MP3, FLAC, Vorbis), the system (AAC), here (WAV, AIFF).
#include "Bytes.hpp"
#include <cmath>
#include <memory>

namespace confluence {

struct Source {
	int rate = 0, channels = 0;
	int64_t frames = -1;   // as the file says; -1: it does not
	bool plain = false;    // whole numbers of 16 bits at most: they are kept as they are
	virtual ~Source() {}
	/// The next frames, two channels, side by side: how many. 0: the end.
	virtual int read(float* out, int n) = 0;
};

enum class Kind { NONE, WAV, AIFF, MP3, FLAC, OGG_VORBIS, OGG_FLAC, OGG_OPUS, MP4, AAC };
/// By its first bytes; its name decides only when they say nothing.
Kind kindOf(bytes::In& in, const std::string& path);

/// What an encoder put before the sound of an MP4 and how long the sound is, in seconds (its edit list, or iTunes' note).
void mp4Trim(bytes::In& in, double& skip, double& length);

std::unique_ptr<Source> openMp3(std::vector<uint8_t>&& file);
std::unique_ptr<Source> openFlac(const std::string& path);
std::unique_ptr<Source> openVorbis(std::vector<uint8_t>&& file);
std::unique_ptr<Source> openPcm(const std::string& path, Kind k, std::string& why);
std::unique_ptr<Source> openSystem(const std::string& path, std::string& why);  // AAC, ALAC: Media Foundation, AudioToolbox
/// Null: `why` in a few words.
std::unique_ptr<Source> openSource(const std::string& path, std::string& why);

}  // namespace confluence
