#pragma once
// CONFLUENCE, the DJ table: four decks where whole pieces of music (or the other machines of the
// session) flow into one. This file is what its parts share, without Rack nor threads:
//
//   Track.hpp    a piece in memory, and what is known of it (here)
//   Library.*    the files of the disk: read, analysed once, kept, searched
//   Deck.hpp     a deck: play, tempo with the pitch kept, cues, loops, the hand on the record
//   Mixer.hpp    gains, equalisers, filters, crossfader, effects, headphones
//
// Times are in SECONDS OF THE FILE (double), whatever the engine's rate: a cue, a grid and a loop
// are still right after a change of rate. A Track never changes once it is given to a deck.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace confluence {

constexpr int kDecks = 4;
constexpr int kCues = 8;

/// The beats of a piece: one tempo, and where a bar starts. bpm 0: not known.
struct Grid {
	double bpm = 0.0;
	double first = 0.0;      // seconds: a downbeat (may be under 0)
	float confidence = 0.f;  // 0..1; 1: set by hand
	bool byHand = false;     // never analysed again
	bool ok() const { return bpm > 0.0; }
	double beat() const { return bpm > 0.0 ? 60.0 / bpm : 0.0; }
	double beatAt(double seconds) const { return (seconds - first) * bpm / 60.0; }     // beats since `first`
	double secondsAt(double beats) const { return first + beats * beat(); }
	/// The nearest line of `every` beats.
	double snap(double seconds, double every = 1.0) const {
		return ok() ? secondsAt(std::round(beatAt(seconds) / every) * every) : seconds;
	}
};

/// A key: 0-11 C to B major, 12-23 C to B minor, -1 not known.
inline const char* keyName(int key) {
	static const char* const n[24] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B",
	                                  "Cm", "C#m", "Dm", "Ebm", "Em", "Fm", "F#m", "Gm", "G#m", "Am", "Bbm", "Bm"};
	return key >= 0 && key < 24 ? n[key] : "";
}
/// Its hour on the wheel of the keys that mix, 1-12, and its ring (A minor, B major): A minor = 8A, C = 8B.
inline int wheelHour(int key) {
	if (key < 0 || key > 23) return 0;
	const int major = key < 12 ? key : (key - 12 + 3) % 12;  // the relative major
	return (major * 7 + 7) % 12 + 1;
}
inline bool wheelMinor(int key) { return key >= 12; }
inline std::string wheelName(int key) { return key < 0 || key > 23 ? std::string() : std::to_string(wheelHour(key)) + (wheelMinor(key) ? "A" : "B"); }
/// How well two keys mix: 3 the same, 2 one step on the wheel or its relative, 1 two steps, 0 no; not known: 1.
inline int keysMix(int a, int b) {
	if (a < 0 || b < 0) return 1;
	const int d = std::abs(wheelHour(a) - wheelHour(b)), step = std::min(d, 12 - d);
	const bool ring = wheelMinor(a) == wheelMinor(b);
	if (step == 0) return ring ? 3 : 2;
	if (step == 1) return ring ? 2 : 1;
	return step == 2 && ring ? 1 : 0;
}

/// A point kept with the piece. len > 0: a loop.
struct Cue {
	double at = -1.0;  // seconds, under 0 with `used` false: none
	double len = 0.0;
	bool used = false;
	uint8_t colour = 0;  // 0-7
	std::string name;    // "Drop", 15 letters at most
};

/// The picture of the sound: kWaveRate columns a second.
constexpr int kWaveRate = 150;
struct WaveColumn {
	uint8_t peak = 0;               // 0..255: the highest sample of the column, 255 = the file's peak
	uint8_t low = 0, mid = 0, high = 0;  // the share of each band (under 200 Hz, to 2.5 kHz, over), 0..255
};

/// What the library knows of a file.
struct Facts {
	uint64_t id = 0;  // of the library: never used twice; 0: a file it does not hold
	std::string path;
	std::string title, artist, album, genre, label, comment;
	int year = 0, rating = 0;  // 0-5
	float seconds = 0.f;
	int fileRate = 0, bitrate = 0;  // Hz, kb/s
	int64_t size = 0, modified = 0, added = 0, lastPlayed = 0;  // bytes, Unix times
	int plays = 0;
	bool analysed = false, missing = false;
	std::string bad;  // why it cannot be read, in a few words; empty: it can
	Grid grid;
	int key = -1;
	float loudness = -14.f;  // LUFS, integrated
	float peak = 1.f;        // of the file, 1 = full scale
	float energy = 0.f;      // 1..10: how hard it plays, to sort a set; 0: not known
	double mainCue = 0.0;    // seconds: where CUE goes the first time (the first sound)
	Cue cue[kCues];
	std::string shown() const { return artist.empty() ? title : artist + " - " + title; }
};

/// A piece in memory, whole, at the engine's rate.
struct Track {
	Facts facts;
	float rate = 48000.f;
	int64_t frames = 0;
	std::vector<int16_t> pcm;  // two channels, always
	float scale = 1.f / 32768.f;  // of the 16 bits, to -1..1
	std::vector<WaveColumn> wave;
	double seconds() const { return rate > 0.f ? double(frames) / rate : 0.0; }
};

}  // namespace confluence
