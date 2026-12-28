#pragma once
// ÉPINE (lot 16): a file of the disk for a pad, by CONFLUENCE's decoder (WAV, AIFF, MP3, FLAC, OGG,
// M4A where the system can). On the thread of Files, never the window's nor the audio's.
#include "../confluence/Library.hpp"
#include "Files.hpp"

namespace epine {

inline bool readSound(const std::string& path, float rate, FileTake& out, std::string& why, const std::atomic<bool>& stop) {
	confluence::Facts facts;
	if (confluence::readTags(path, facts, why) && facts.seconds > 1200.f) {  // an MP3 is read whole before its first sound
		why = "longer than 20 minutes";
		return false;
	}
	confluence::Track t;
	if (!confluence::decodeFile(path, rate, t, why, &stop, kFileMaxSec))
		return false;
	out.rate = t.rate;
	out.scale = t.scale;
	out.frames = static_cast<int>(std::min<int64_t>(t.frames, static_cast<int64_t>(kFileMaxSec * t.rate)));
	out.lr.assign(t.pcm.begin(), t.pcm.begin() + 2 * static_cast<std::ptrdiff_t>(out.frames));
	return true;
}

}  // namespace epine
