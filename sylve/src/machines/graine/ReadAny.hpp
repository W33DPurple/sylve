#pragma once
// GRAINE (lot 20): the files that are neither WAV nor AIFF (MP3, FLAC, OGG, M4A and AAC where the
// system can), by CONFLUENCE's decoder (confluence/Codecs.hpp). Bank.hpp asks it, once the module
// has given it (setDecoder): the tests of the voices do without it. The loader's thread.
#include "../confluence/Library.hpp"
#include "../confluence/Codecs.hpp"
#include "Bank.hpp"

namespace graine {

/// `path` as stereo frames of 16 bits at its own rate, its first `seconds` at most (`cut`: it had
/// more). A file that goes over the full scale (an MP3 of a loud master) is turned down as a
/// whole, not clipped; a quiet one stays quiet. False: `why`, in a few words.
inline bool readAny(const std::string& path, float seconds, std::vector<int16_t>& out, int& frames, float& rate, bool& cut, std::string& why) {
	cut = false;
	confluence::Facts facts;
	if (confluence::readTags(path, facts, why) && facts.seconds > 1200.f) {  // an MP3 is read whole before its first sound
		why = "longer than 20 minutes";
		return false;
	}
	why.clear();
	std::unique_ptr<confluence::Source> s = confluence::openSource(path, why);
	if (!s) {
		if (why.empty())
			why = "not a sound file";
		return false;
	}
	if (s->rate < 1000 || s->rate > 768000) {
		why = "damaged";
		return false;
	}
	rate = static_cast<float>(s->rate);
	const size_t most = static_cast<size_t>(seconds * rate);
	out.clear();
	if (s->frames > 0)
		out.reserve(2 * (std::min(most, static_cast<size_t>(s->frames)) + kGuardFrames));
	constexpr int kBlock = 4096;
	std::vector<float> x(2 * kBlock);
	float gain = 1.f;
	size_t n = 0;
	while (true) {
		const int got = s->read(x.data(), kBlock);
		if (got <= 0)
			break;
		if (n >= most) {
			cut = true;
			break;
		}
		const size_t take = std::min(static_cast<size_t>(got), most - n);
		cut = cut || take < static_cast<size_t>(got);
		float top = 0.f;
		for (size_t i = 0; i < 2 * take; i++) {
			if (!std::isfinite(x[i]))
				x[i] = 0.f;
			x[i] = std::max(-64.f, std::min(64.f, x[i]));
			top = std::max(top, std::fabs(x[i]));
		}
		if (top * gain > 1.f) {
			const float to = 1.f / top, by = to / gain;
			for (int16_t& v : out)
				v = static_cast<int16_t>(std::lround(v * by));
			gain = to;
		}
		for (size_t i = 0; i < 2 * take; i++)
			out.push_back(static_cast<int16_t>(std::lround(x[i] * gain * 32767.f)));
		n += take;
		if (cut)
			break;
	}
	if (n < 2) {
		why = "empty";
		return false;
	}
	frames = static_cast<int>(n);
	return true;
}

}  // namespace graine
