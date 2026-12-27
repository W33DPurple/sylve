#pragma once
// The audio tracks of the arrangement: pieces of sound files placed on the bars. Pure C++,
// as Timeline.hpp (app/tests/audio_check.cpp). Everything is in ticks (arr::kBeat a beat):
// a file has a tempo of its own (`bpm`: the rack's when it was recorded, the one found or
// said for a file dropped), and its second s is its tick s * bpm / 60 * kBeat. So a cut, a
// move, a bar taken out never ask what the tempo is.
//   follow   the file is stretched to the tempo of the song, its pitch kept
//   else     it runs at its own speed from the start of the piece
//   loop     the file's first `loop` ticks, again and again
#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace arr {

constexpr int kBeat = 24;  // ticks (core::kPPQN)
constexpr int kAudioTracks = 8;

struct AudioTrack {
	bool on = false;
	std::string name;
	int channel = -1;       // of Core, 0..15; -1: not chosen yet
	int input = 0;          // of the card: what it records
	bool stereo = false;    // with the one after it
	float gain = 0.f;       // dB
	bool muted = false;
	bool operator==(const AudioTrack& b) const {
		return on == b.on && name == b.name && channel == b.channel && input == b.input && stereo == b.stereo && gain == b.gain && muted == b.muted;
	}
};

struct AudioClip {
	int track = 0;
	int32_t t = 0, len = 0;   // where, on the song
	std::string file;         // a name in the session's folder of sounds, or a whole path
	int32_t in = 0;           // the file's tick heard at `t`
	int32_t loop = 0;         // 0: once
	double bpm = 120.0;       // of the file; not `follow`: the song's when it was placed, a ruler and no more
	bool follow = true;
	float gain = 0.f;         // dB
	int32_t fadeIn = 0, fadeOut = 0;
	bool muted = false;
	int32_t end() const { return t + len; }
	/// The file's tick heard at the song's tick `x` (inside the piece).
	int32_t at(int32_t x) const {
		const int64_t p = int64_t(in) + x - t;
		return int32_t(loop > 0 ? p % loop : p);
	}
	double seconds(double tick, int beat) const { return tick * 60.0 / (bpm * beat); }
	bool operator==(const AudioClip& b) const {
		return track == b.track && t == b.t && len == b.len && file == b.file && in == b.in && loop == b.loop && bpm == b.bpm && follow == b.follow && gain == b.gain
			&& fadeIn == b.fadeIn && fadeOut == b.fadeOut && muted == b.muted;
	}
	/// What is left of it in [a, b); its fades stay on the ends that are still its own.
	AudioClip part(int32_t a, int32_t b) const {
		AudioClip c = *this;
		a = std::max(a, t), b = std::min(b, end());
		if (b <= a) return c.len = 0, c;
		c.t = a, c.len = b - a, c.in = at(a);
		if (a > t) c.fadeIn = 0;
		if (b < end()) c.fadeOut = 0;
		c.fadeIn = std::min(c.fadeIn, c.len), c.fadeOut = std::min(c.fadeOut, c.len - c.fadeIn);
		return c;
	}
};

/// The pieces of every track, in the order of (track, t); on one track they never overlap.
struct AudioLanes {
	using Pick = std::function<bool(int track)>;
	AudioTrack tracks[kAudioTracks];
	std::vector<AudioClip> clips;
	bool operator==(const AudioLanes& b) const { return clips == b.clips && std::equal(tracks, tracks + kAudioTracks, b.tracks); }
	bool empty() const {
		for (const AudioTrack& t : tracks) if (t.on) return false;
		return clips.empty();
	}
	/// A track more, -1: there are eight.
	int add(const std::string& name) {
		for (int k = 0; k < kAudioTracks; k++)
			if (!tracks[k].on) return tracks[k] = AudioTrack(), tracks[k].on = true, tracks[k].name = name.empty() ? "AUDIO " + std::to_string(k + 1) : name, k;
		return -1;
	}
	void remove(int track) {
		clips.erase(std::remove_if(clips.begin(), clips.end(), [&](const AudioClip& c) { return c.track == track; }), clips.end());
		tracks[track] = AudioTrack();
	}

	const AudioClip* at(int track, int32_t x) const {
		for (const AudioClip& c : clips) if (c.track == track && x >= c.t && x < c.end()) return &c;
		return nullptr;
	}
	int32_t last() const {
		int32_t e = 0;
		for (const AudioClip& c : clips) e = std::max(e, c.end());
		return e;
	}
	void sort() {
		std::sort(clips.begin(), clips.end(), [](const AudioClip& a, const AudioClip& b) { return a.track != b.track ? a.track < b.track : a.t < b.t; });
	}
	/// Nothing left of these tracks in [a, b).
	void erase(int32_t a, int32_t b, const Pick& sel) {
		if (b <= a) return;
		std::vector<AudioClip> r;
		for (const AudioClip& c : clips) {
			if (!sel(c.track) || c.end() <= a || c.t >= b) { r.push_back(c); continue; }
			for (const AudioClip& p : {c.part(c.t, a), c.part(b, c.end())}) if (p.len > 0) r.push_back(p);
		}
		clips = std::move(r), sort();
	}
	/// Laid over what was there.
	void put(const AudioClip& c) {
		if (c.len <= 0 || c.t < 0) return;
		erase(c.t, c.end(), [&](int k) { return k == c.track; });
		clips.push_back(c), sort();
	}
	/// Two pieces instead of one: the sound is the same.
	bool split(int track, int32_t x) {
		for (AudioClip& c : clips)
			if (c.track == track && x > c.t && x < c.end()) {
				const AudioClip b = c.part(x, c.end());
				c = c.part(c.t, x);
				clips.push_back(b), sort();
				return true;
			}
		return false;
	}
	/// [a, b), from 0.
	std::vector<AudioClip> copy(int32_t a, int32_t b, const Pick& sel) const {
		std::vector<AudioClip> r;
		for (const AudioClip& c : clips)
			if (sel(c.track))
				if (AudioClip p = c.part(a, b); p.len > 0) p.t -= a, r.push_back(p);
		return r;
	}
	/// `n` ticks copied go to `x`: silence too, on the tracks chosen.
	void paste(int32_t x, int32_t n, const std::vector<AudioClip>& in, const Pick& sel) {
		erase(x, x + n, sel);
		for (AudioClip c : in) c.t += x, put(c);
	}
	void close(int32_t a, int32_t b) {
		if (b <= a) return;
		erase(a, b, [](int) { return true; });
		for (AudioClip& c : clips) if (c.t >= b) c.t -= b - a;
	}
	/// `n` ticks of silence at `a`.
	void open(int32_t a, int32_t n) {
		if (n <= 0) return;
		for (int k = 0; k < kAudioTracks; k++) split(k, a);
		for (AudioClip& c : clips) if (c.t >= a) c.t += n;
	}
};

}  // namespace arr
