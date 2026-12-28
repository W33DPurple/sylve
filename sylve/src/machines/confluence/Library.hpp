#pragma once
// CONFLUENCE's library: the music files of the folders chosen, read, analysed once and kept.
// No Rack here. Every function of Library is called by ONE thread (the window's) and never waits
// for a disk: its own threads scan, read the tags, analyse, and load the pieces for the decks.
#include "Track.hpp"
#include <atomic>
#include <functional>

namespace confluence {

/// Decodes a whole file (WAV, AIFF, MP3, FLAC, OGG, M4A/AAC where the system can), its tags apart.
/// `rate`: what the engine wants, converted. False: `why` in a few words. `stop`: given up.
/// `longest` > 0: only its first seconds, whatever length it says it has (up to 0.7 s more).
bool decodeFile(const std::string& path, float rate, Track& out, std::string& why, const std::atomic<bool>* stop = nullptr, double longest = 0.0);
/// Only its tags, its length, its rate.
bool readTags(const std::string& path, Facts& out, std::string& why);
/// The cover in the file (JPEG or PNG bytes), empty: none.
std::vector<uint8_t> readCover(const std::string& path);
/// Tempo and downbeat, key, loudness, energy, first sound, the picture. A grid set by hand is kept.
void analyse(Track& t, const std::atomic<bool>* stop = nullptr);
/// Only the picture, for a piece already analysed: the library keeps none on the disk.
void picture(Track& t, const std::atomic<bool>* stop = nullptr);
bool canRead(const std::string& path);  // by its extension

enum class Sort : uint8_t { ARTIST, TITLE, BPM, KEY, GENRE, SECONDS, ENERGY, RATING, ADDED, PLAYED, PLAYS, MATCH };

/// What is looked for. Everything empty: the whole list.
struct Search {
	/// Words found anywhere in the title, artist, album, genre, label, comment or file name, accents and
	/// capitals apart. Also: "bpm:140-146", "bpm:142", "key:8A", "key:Am", "genre:psy", "artist:x",
	/// "year:2015-2020", "stars:4", "new" (added in the last 30 days), "unplayed", "-word" (without it).
	/// More: title: album: label: comment: file: energy:7-9 length:5-8 (minutes); ">140", "140+", "<150" for any number;
	/// "key:8" both rings, "key:8A,9A"; "stars:4" is four or five; words between quotes are only words.
	std::string words;
	std::string folder;   // under it only
	uint64_t list = 0;    // of this playlist only (in its order when `sort` is not asked)
	bool sorted = false;
	Sort sort = Sort::ARTIST;
	bool down = false;
	// what plays now, for Sort::MATCH: near in tempo (its double and its half too), in key, in energy
	float bpm = 0.f;
	int key = -1;
	float energy = 0.f;
	float within = 0.08f;  // how far the tempo may go
	bool onlyMatch = false;
};

struct Playlist {
	uint64_t id = 0;
	std::string name;
	std::string from;  // empty: made here; "Traktor", "rekordbox", "M3U": imported
	std::vector<uint64_t> tracks;
	Search smart;      // a list that fills itself
	bool isSmart = false;
};

struct Progress {
	int files = 0, analysed = 0, toAnalyse = 0, bad = 0;
	bool scanning = false;
	std::string now;  // the file on the bench
};

class Library {
public:
	Library();
	~Library();  // the threads stopped, what changed written
	Library(const Library&) = delete;
	Library& operator=(const Library&) = delete;

	/// `home`: the folder where it keeps its list, its pictures and its playlists.
	void open(const std::string& home);
	void step();  // each frame: what the threads found is taken. Cheap.
	uint32_t edition() const;  // moves when something seen has changed

	const std::vector<std::string>& folders() const;
	void addFolder(const std::string& path);
	void removeFolder(const std::string& path);  // the files stay on the disk, their analysis is kept
	void rescan();
	uint64_t addFile(const std::string& path);   // one file dropped: at once in the list
	Progress progress() const;
	void rest(bool on);  // on: the analysis waits (the engine is loaded, a set is being played)

	std::vector<uint64_t> search(const Search& s) const;
	const Facts* get(uint64_t id) const;  // until the next step()
	std::vector<std::string> genres() const;

	/// What the hand changes, kept at once: tags are written in the library, NEVER in the file.
	void setGrid(uint64_t id, const Grid& g);
	void setCue(uint64_t id, int n, const Cue& c);
	void setMainCue(uint64_t id, double seconds);
	void setKey(uint64_t id, int key);
	void setRating(uint64_t id, int stars);
	void analyseAgain(uint64_t id);
	void played(uint64_t id);  // counted, and written in the history of the day (a playlist)

	const std::vector<Playlist>& playlists() const;
	uint64_t newPlaylist(const std::string& name);
	/// A list that fills itself with what `what` finds; the same call with an `id` changes it.
	uint64_t newSmart(const std::string& name, const Search& what, uint64_t id = 0);
	void renamePlaylist(uint64_t id, const std::string& name);
	void deletePlaylist(uint64_t id);
	void putIn(uint64_t playlist, uint64_t track, int at = -1);  // -1: at its end
	void takeOut(uint64_t playlist, int at);
	void move(uint64_t playlist, int from, int to);
	/// Traktor's collection.nml, rekordbox's XML, M3U / M3U8: tracks, playlists, grids, cues. Returns what was done, in words.
	std::string import(const std::string& path);
	std::string exportM3u(uint64_t playlist, const std::string& path) const;

	/// A piece for a deck, on a thread of its own: `done` is called from step(), the piece null when it cannot be read.
	/// The sound comes first: a piece never analysed is given with its picture and its grid found before `done`.
	void load(uint64_t id, float rate, std::function<void(std::shared_ptr<const Track>, const std::string& why)> done);

private:
	struct Inside;
	std::unique_ptr<Inside> in_;
};

}  // namespace confluence
