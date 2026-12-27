// CONFLUENCE's library. Everything here belongs to the window's thread, but what the threads at
// the bottom of the file hand over through a box emptied by step():
//
//   the walker    goes through the folders, reads the tags           (low priority)
//   the bench     decodes and analyses, one file at a time           (low priority, stops for rest())
//   the hands     two: a piece for a deck, at once
//   the clerk     writes the list
//
// The list, `library.txt` in `home`: one line of JSON for the head, one for each file, one for each
// playlist, one that says it is whole. Written beside, then renamed; the one before it is kept. A
// line that cannot be read loses one file, not the others.
#include "Library.hpp"
#include "Bytes.hpp"
#include "Import.hpp"
#include <jansson.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <sys/stat.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <pthread.h>
#endif

namespace confluence {
namespace {

namespace fs = std::filesystem;
typedef std::shared_ptr<const Facts> Known;

int64_t now() { return int64_t(std::time(nullptr)); }
double clockSeconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

/// The same file, however its path is written.
std::string placeOf(const std::string& path) {
	std::string s;
	s.reserve(path.size());
	for (char c : path) {
#ifdef _WIN32
		if (c == '\\') c = '/';
		if (c >= 'A' && c <= 'Z') c = char(c + 32);
#endif
		if (c == '/' && !s.empty() && s.back() == '/' && s.size() > 1) continue;
		s += c;
	}
	while (s.size() > 1 && s.back() == '/') s.pop_back();
	return s;
}
bool under(const std::string& place, const std::string& folder) {
	return place.size() > folder.size() && place.compare(0, folder.size(), folder) == 0 && (place[folder.size()] == '/' || folder.back() == '/');
}
/// A path as the system writes it.
std::string proper(const std::string& path) {
#ifdef _WIN32
	std::string s = path;
	for (char& c : s)
		if (c == '/') c = '\\';
	while (s.size() > 3 && s.back() == '\\') s.pop_back();
	if (s.size() == 2 && s[1] == ':') s += '\\';
	return s;
#else
	std::string s = path;
	while (s.size() > 1 && s.back() == '/') s.pop_back();
	return s;
#endif
}
bool stamp(const std::string& path, int64_t& size, int64_t& modified) {
#ifdef _WIN32
	struct _stat64 st;
	try {
		if (_wstat64(fs::u8path(path).c_str(), &st)) return false;
	}
	catch (...) { return false; }
#else
	struct stat st;
	if (stat(path.c_str(), &st)) return false;
#endif
	size = int64_t(st.st_size), modified = int64_t(st.st_mtime);
	return true;
}
void behind() {  // this thread lets the sound pass first
#ifdef _WIN32
	SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
#elif defined(__APPLE__)
	pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
#else
	if (nice(10) == -1) {}  // of this thread alone, on Linux
#endif
}

enum Hand : uint8_t { KEY = 1, MAIN = 2, STARS = 4 };

struct Entry {
	std::shared_ptr<Facts> f;
	std::string place;   // placeOf(path)
	std::string hay;     // what the words are looked for in, folded, a line for each: title, artist, album, genre, label, comment, file
	uint32_t line[6] = {};  // where each of them ends
	std::string artist, title, genre;  // folded, to sort
	uint8_t hand = 0;    // set by the user: a new reading leaves them
	bool alone = false;  // dropped or imported: shown though no folder holds it
	bool shown = true;
	bool moveIn = false; // imported from another program: its grid is compared with the sound once
	bool asked = false;  // on the bench, or waiting for it
};

// ---------------------------------------------------------------- the list on the disk

json_t* text(const std::string& s) {
	json_t* j = json_stringn(s.data(), s.size());
	return j ? j : json_string("");
}
void put(json_t* j, const char* k, const std::string& s) { if (!s.empty()) json_object_set_new(j, k, text(s)); }
void put(json_t* j, const char* k, double v, double none = 0.0) { if (v != none && std::isfinite(v)) json_object_set_new(j, k, json_real(v)); }
void put(json_t* j, const char* k, int64_t v) { if (v) json_object_set_new(j, k, json_integer(int64_t(v))); }
std::string str(json_t* j, const char* k) {
	json_t* v = json_object_get(j, k);
	return json_is_string(v) ? std::string(json_string_value(v), json_string_length(v)) : std::string();
}
double num(json_t* j, const char* k, double none = 0.0) {
	json_t* v = json_object_get(j, k);
	return json_is_number(v) ? json_number_value(v) : none;
}
int64_t whole(json_t* j, const char* k, int64_t none = 0) {
	json_t* v = json_object_get(j, k);
	return json_is_integer(v) ? int64_t(json_integer_value(v)) : json_is_number(v) ? int64_t(json_number_value(v)) : none;
}

struct Written {  // a file as the list keeps it
	Known f;
	uint8_t hand;
	bool alone, moveIn;
};
json_t* toJson(const Written& w) {
	const Facts& f = *w.f;
	json_t* j = json_object();
	json_object_set_new(j, "id", json_integer(int64_t(f.id)));
	put(j, "path", f.path), put(j, "title", f.title), put(j, "artist", f.artist), put(j, "album", f.album), put(j, "genre", f.genre), put(j, "label", f.label), put(j, "comment", f.comment);
	put(j, "year", int64_t(f.year)), put(j, "stars", int64_t(f.rating)), put(j, "seconds", double(f.seconds)), put(j, "rate", int64_t(f.fileRate)), put(j, "kbps", int64_t(f.bitrate));
	put(j, "size", f.size), put(j, "modified", f.modified), put(j, "added", f.added), put(j, "last", f.lastPlayed), put(j, "plays", int64_t(f.plays));
	put(j, "analysed", int64_t(f.analysed)), put(j, "missing", int64_t(f.missing)), put(j, "bad", f.bad);
	if (f.grid.bpm > 0.0) put(j, "bpm", f.grid.bpm), put(j, "first", f.grid.first), put(j, "sure", double(f.grid.confidence)), put(j, "byHand", int64_t(f.grid.byHand));
	if (f.key >= 0) json_object_set_new(j, "key", json_integer(f.key));
	put(j, "lufs", double(f.loudness), -14.0), put(j, "peak", double(f.peak), 1.0), put(j, "energy", double(f.energy)), put(j, "cue", f.mainCue);
	json_t* cues = nullptr;
	for (int n = 0; n < kCues; n++)
		if (f.cue[n].used) {
			const Cue& c = f.cue[n];
			json_t* o = json_object();
			json_object_set_new(o, "n", json_integer(n)), json_object_set_new(o, "at", json_real(c.at)), put(o, "len", c.len), put(o, "colour", int64_t(c.colour)), put(o, "name", c.name);
			if (!cues) cues = json_array();
			json_array_append_new(cues, o);
		}
	if (cues) json_object_set_new(j, "cues", cues);
	put(j, "hand", int64_t(w.hand)), put(j, "alone", int64_t(w.alone)), put(j, "moveIn", int64_t(w.moveIn));
	return j;
}
void fromJson(json_t* j, Facts& f, Entry& e) {
	f.id = uint64_t(whole(j, "id")), f.path = str(j, "path"), f.title = str(j, "title"), f.artist = str(j, "artist"), f.album = str(j, "album"), f.genre = str(j, "genre"), f.label = str(j, "label"), f.comment = str(j, "comment");
	f.year = int(whole(j, "year")), f.rating = int(std::min<int64_t>(5, std::max<int64_t>(0, whole(j, "stars")))), f.seconds = float(num(j, "seconds")), f.fileRate = int(whole(j, "rate")), f.bitrate = int(whole(j, "kbps"));
	f.size = whole(j, "size"), f.modified = whole(j, "modified"), f.added = whole(j, "added"), f.lastPlayed = whole(j, "last"), f.plays = int(whole(j, "plays"));
	f.analysed = whole(j, "analysed") != 0, f.missing = whole(j, "missing") != 0, f.bad = str(j, "bad");
	f.grid.bpm = num(j, "bpm"), f.grid.first = num(j, "first"), f.grid.confidence = float(num(j, "sure")), f.grid.byHand = whole(j, "byHand") != 0;
	if (!(f.grid.bpm > 0.0 && f.grid.bpm < 1000.0)) f.grid = Grid();
	const int64_t key = whole(j, "key", -1);
	f.key = key >= 0 && key < 24 ? int(key) : -1;
	f.loudness = float(num(j, "lufs", -14.0)), f.peak = float(num(j, "peak", 1.0)), f.energy = float(num(j, "energy")), f.mainCue = num(j, "cue");
	json_t* cues = json_object_get(j, "cues");
	for (size_t i = 0; i < json_array_size(cues); i++) {
		json_t* o = json_array_get(cues, i);
		const int64_t n = whole(o, "n", -1);
		if (n < 0 || n >= kCues) continue;
		Cue& c = f.cue[n];
		c.used = true, c.at = num(o, "at"), c.len = std::max(0.0, num(o, "len")), c.colour = uint8_t(whole(o, "colour") & 7), c.name = str(o, "name");
	}
	e.hand = uint8_t(whole(j, "hand")), e.alone = whole(j, "alone") != 0, e.moveIn = whole(j, "moveIn") != 0;
}
const char* const kSorts[] = {"artist", "title", "bpm", "key", "genre", "seconds", "energy", "rating", "added", "played", "plays", "match"};
json_t* toJson(const Playlist& p) {
	json_t* j = json_object();
	json_object_set_new(j, "list", json_integer(int64_t(p.id)));
	json_object_set_new(j, "name", text(p.name)), put(j, "from", p.from);
	json_t* a = json_array();
	for (uint64_t t : p.tracks) json_array_append_new(a, json_integer(int64_t(t)));
	json_object_set_new(j, "tracks", a);
	if (p.isSmart) {
		json_t* s = json_object();
		put(s, "words", p.smart.words), put(s, "folder", p.smart.folder), put(s, "sorted", int64_t(p.smart.sorted)), put(s, "down", int64_t(p.smart.down)), put(s, "sort", std::string(kSorts[int(p.smart.sort)]));
		json_object_set_new(j, "smart", s);
	}
	return j;
}
void fromJson(json_t* j, Playlist& p) {
	p.id = uint64_t(whole(j, "list")), p.name = str(j, "name"), p.from = str(j, "from");
	json_t* a = json_object_get(j, "tracks");
	for (size_t i = 0; i < json_array_size(a); i++) p.tracks.push_back(uint64_t(json_integer_value(json_array_get(a, i))));
	if (json_t* s = json_object_get(j, "smart")) {
		p.isSmart = true, p.smart.words = str(s, "words"), p.smart.folder = str(s, "folder"), p.smart.sorted = whole(s, "sorted") != 0, p.smart.down = whole(s, "down") != 0;
		const std::string sort = str(s, "sort");
		for (int k = 0; k < int(sizeof(kSorts) / sizeof(kSorts[0])); k++)
			if (sort == kSorts[k]) p.smart.sort = Sort(k);
	}
}

struct Snapshot {
	uint64_t next = 1;
	std::vector<std::string> folders;
	std::vector<Written> files;
	std::vector<Playlist> lists;
};
/// False: the disk refused; the old list is still there.
bool write(const std::string& home, const Snapshot& s) {
	try {
		const fs::path dir = fs::u8path(home), last = dir / "library.txt", old = dir / "library.old.txt", fresh = dir / "library.new.txt";
#ifdef _WIN32
		FILE* f = _wfopen(fresh.c_str(), L"wb");
#else
		FILE* f = std::fopen(fresh.c_str(), "wb");
#endif
		if (!f) return false;
		std::string buffer;
		bool ok = true;
		auto line = [&](json_t* j) {
			char* t = json_dumps(j, JSON_COMPACT | JSON_REAL_PRECISION(14));
			json_decref(j);
			if (!t) return;
			buffer += t, buffer += '\n';
			std::free(t);
			if (buffer.size() > (1 << 20)) ok = ok && std::fwrite(buffer.data(), 1, buffer.size(), f) == buffer.size(), buffer.clear();
		};
		json_t* head = json_object();
		json_object_set_new(head, "confluence", json_integer(1)), json_object_set_new(head, "next", json_integer(int64_t(s.next)));
		json_t* a = json_array();
		for (const std::string& x : s.folders) json_array_append_new(a, text(x));
		json_object_set_new(head, "folders", a), line(head);
		for (const Written& w : s.files) line(toJson(w));
		for (const Playlist& p : s.lists) line(toJson(p));
		json_t* end = json_object();
		json_object_set_new(end, "end", json_integer(int64_t(s.files.size()))), line(end);
		ok = ok && std::fwrite(buffer.data(), 1, buffer.size(), f) == buffer.size() && !std::fflush(f);
#ifdef _WIN32
		ok = ok && !_commit(_fileno(f));
#else
		ok = ok && !fsync(fileno(f));
#endif
		ok = !std::fclose(f) && ok;
		std::error_code e;
		if (!ok) { fs::remove(fresh, e); return false; }
		if (fs::exists(last, e)) fs::rename(last, old, e);
		fs::rename(fresh, last, e);
		if (e) { fs::rename(old, last, e); return false; }
		return true;
	}
	catch (std::exception&) { return false; }
}

// ---------------------------------------------------------------- what is looked for

struct Term {
	enum What { TEXT, BPM, KEY, YEAR, STARS, ENERGY, SECONDS, NEW, UNPLAYED } what = TEXT;
	bool no = false;
	int field = -1;  // TEXT: of `line`, -1 anywhere
	std::string word;
	double lo = 0.0, hi = 0.0;
	uint32_t keys = 0;
};
/// "140-146", "142", ">140", "140+", "<150". False: nothing said yet.
bool rangeOf(const std::string& s, double half, double& lo, double& hi) {
	double v[2] = {};
	int k = 0;
	bool any[2] = {};
	double unit = 0.0;
	bool less = false, more = false;
	for (char c : s) {
		if (c >= '0' && c <= '9') any[k] = true, unit > 0.0 ? (v[k] += (c - '0') * unit, unit *= 0.1) : (v[k] = 10.0 * v[k] + (c - '0'));
		else if (c == '.' || c == ',') unit = 0.1;
		else if (c == '-' && !k && any[0]) k = 1, unit = 0.0;
		else if (c == '<') less = true;
		else if (c == '>' || c == '+') more = true;
	}
	if (!any[0]) return false;
	if (any[1]) lo = std::min(v[0], v[1]), hi = std::max(v[0], v[1]);
	else if (less) lo = -1e9, hi = v[0];
	else if (more || k) lo = v[0], hi = 1e9;
	else lo = v[0] - half, hi = v[0] + half - 1e-9;
	return true;
}
std::vector<Term> termsOf(const std::string& words) {
	std::vector<Term> out;
	const std::string s = bytes::fold(words);
	static const char* const fields[] = {"title", "artist", "album", "genre", "label", "comment", "file"};
	for (size_t i = 0; i < s.size();) {
		if (s[i] == ' ' || s[i] == '\t') { i++; continue; }
		Term t;
		if (s[i] == '-' && i + 1 < s.size() && s[i + 1] != ' ') t.no = true, i++;
		std::string name, value;
		bool quoted = false;
		while (i < s.size() && s[i] != ' ' && s[i] != '\t') {
			if (s[i] == '"') {
				const size_t e = s.find('"', i + 1);
				value += s.substr(i + 1, e == std::string::npos ? e : e - i - 1), i = e == std::string::npos ? s.size() : e + 1, quoted = true;
			}
			else if (s[i] == ':' && name.empty() && !quoted && !value.empty()) name = value, value.clear(), i++;
			else value += s[i++];
		}
		bool known = true;
		if (name == "bpm" || name == "tempo") {
			if (!rangeOf(value, 0.5, t.lo, t.hi)) continue;
			t.what = Term::BPM;
		}
		else if (name == "key") {
			t.what = Term::KEY;
			for (size_t a = 0; a <= value.size();) {  // "8A,9A"; "8": both rings
				size_t e = value.find(',', a);
				if (e == std::string::npos) e = value.size();
				const std::string k = value.substr(a, e - a);
				const int one = bytes::keyOf(k);
				if (one >= 0) t.keys |= 1u << one;
				else if (!k.empty() && k.find_first_not_of("0123456789") == std::string::npos)
					for (int j = 0; j < 24; j++)
						if (std::to_string(wheelHour(j)) == k) t.keys |= 1u << j;
				a = e + 1;
			}
			if (!t.keys) continue;
		}
		else if (name == "year" || name == "energy" || name == "length") {
			if (!rangeOf(value, 0.5, t.lo, t.hi)) continue;
			t.what = name == "year" ? Term::YEAR : name == "energy" ? Term::ENERGY : Term::SECONDS;
			if (t.what == Term::SECONDS) t.lo *= 60.0, t.hi *= 60.0;
		}
		else if (name == "stars" || name == "rating") {
			if (!rangeOf(value, 0.5, t.lo, t.hi)) continue;
			if (t.hi - t.lo < 1.0 && value.find('-') == std::string::npos) t.hi = 9.0;  // "stars:4": four, or five
			t.what = Term::STARS;
		}
		else if (name.empty() && !quoted && value == "new") t.what = Term::NEW;
		else if (name.empty() && !quoted && value == "unplayed") t.what = Term::UNPLAYED;
		else {
			known = name.empty();
			for (int k = 0; k < 7 && !name.empty(); k++)
				if (name == fields[k]) t.field = k, known = true;
			t.word = known ? value : name + ":" + value;
			if (t.word.empty()) continue;
		}
		out.push_back(t);
	}
	return out;
}
bool says(const Term& t, const Entry& e, int64_t today) {
	const Facts& f = *e.f;
	switch (t.what) {
		case Term::BPM: return f.grid.bpm >= t.lo && f.grid.bpm <= t.hi;
		case Term::KEY: return f.key >= 0 && ((t.keys >> f.key) & 1);
		case Term::YEAR: return f.year >= t.lo && f.year <= t.hi;
		case Term::STARS: return f.rating >= t.lo && f.rating <= t.hi;
		case Term::ENERGY: return f.energy >= t.lo && f.energy <= t.hi;
		case Term::SECONDS: return f.seconds >= t.lo && f.seconds <= t.hi;
		case Term::NEW: return today - f.added < 30 * 86400;
		case Term::UNPLAYED: return f.plays == 0;
		default: break;
	}
	if (t.field < 0) return e.hay.find(t.word) != std::string::npos;
	const size_t from = t.field ? e.line[t.field - 1] + 1 : 0, to = t.field < 6 ? e.line[t.field] : e.hay.size();
	const size_t p = e.hay.find(t.word, from);
	return p != std::string::npos && p + t.word.size() <= to;
}

/// How well `f` follows what plays: 0 not at all, 1 like itself.
float mixes(const Facts& f, const Search& s, bool& fits) {
	double tempo = 0.5, key = 0.5, energy = 0.5;
	fits = true;
	if (s.bpm > 0.f) {
		tempo = 0.0;
		if (f.grid.bpm > 0.0)
			for (double r : {1.0, 2.0, 0.5}) tempo = std::max(tempo, (r == 1.0 ? 1.0 : 0.9) * (1.0 - std::fabs(f.grid.bpm * r / s.bpm - 1.0) / std::max(0.005, double(s.within))));
		if (tempo <= 0.0) fits = false;
	}
	if (s.key >= 0) {
		static const double k[4] = {0.0, 0.35, 0.85, 1.0};
		const int m = keysMix(f.key, s.key);
		key = f.key < 0 ? 0.35 : k[m];
		if (f.key >= 0 && m < 2) fits = false;
	}
	if (s.energy > 0.f) energy = f.energy > 0.f ? std::max(0.0, 1.0 - std::fabs(double(f.energy - s.energy)) / 5.0) : 0.3;
	// a tempo out of reach cannot be mixed, whatever its key
	return float(s.bpm > 0.f && tempo <= 0.0 ? 0.1 * (0.6 * key + 0.4 * energy) : 0.42 * tempo + 0.40 * key + 0.18 * energy);
}

}  // namespace

// ================================================================ inside

struct Library::Inside {
	// --- the window's
	std::string home;
	bool opened = false;
	uint32_t edition = 1;
	uint64_t next = 1;
	std::vector<std::string> folders, folderPlaces;
	std::vector<Entry> all;
	std::unordered_map<uint64_t, uint32_t> byId;
	std::unordered_map<std::string, uint32_t> byPlace;
	std::vector<Playlist> lists;
	std::vector<std::shared_ptr<Facts>> before;  // what get() gave stays until the next step()
	bool dirty = false, resting = false, closing = false;
	double wroteAt = 0.0;
	size_t bench = 0;       // where the search for something to analyse goes on
	uint32_t benchEdition = 0;

	struct Order {
		std::vector<uint32_t> rank;
		uint32_t of = 0;
	};
	mutable Order artist, title, genre;
	mutable uint32_t names = 1;  // moves when a name does
	mutable Progress seen;
	mutable uint32_t seenAt = 0, genresAt = 0;
	mutable std::vector<std::string> genreList;

	// --- the box: what the threads found, taken by step()
	std::mutex box;
	std::deque<std::function<void(Inside&)>> found;
	void tell(std::function<void(Inside&)> f) {
		std::lock_guard<std::mutex> l(box);
		found.push_back(std::move(f));
	}
	std::atomic<bool> quit{false};

	// --- the walker
	struct Walk {
		bool whole = false;                     // all the folders; else only `files`
		std::vector<std::string> folders;
		std::vector<Known> known;               // what the list holds, when whole
		std::vector<std::pair<uint64_t, std::string>> files;
	};
	std::mutex walkLock;
	std::condition_variable walkBell;
	std::deque<Walk> walks;
	std::atomic<int> walking{0};
	std::atomic<bool> walkAgain{false};         // the folders have changed: this one stops
	std::thread walker;

	// --- the bench
	struct Job { uint64_t id; Known f; bool moveIn; };
	std::mutex benchLock;
	std::condition_variable benchBell;
	std::deque<Job> jobs;
	std::atomic<int> waiting{0};                // jobs given and not come back
	std::atomic<bool> benchStop{false}, benchRest{false};
	std::atomic<int> loading{0};
	std::string onBench;                        // under benchLock
	std::thread benchThread;

	// --- the hands
	struct Load { Known f; bool moveIn; float rate; std::function<void(std::shared_ptr<const Track>, const std::string&)> done; };
	std::mutex handLock;
	std::condition_variable handBell;
	std::deque<Load> loads;
	std::thread hand[2];

	// --- the clerk
	std::mutex clerkLock;
	std::condition_variable clerkBell;
	std::unique_ptr<Snapshot> toWrite;
	std::atomic<bool> writing{false};
	std::thread clerk;

	// ---------------------------------------------------------------- the entries

	Entry* find(uint64_t id) {
		const auto i = byId.find(id);
		return i == byId.end() ? nullptr : &all[i->second];
	}
	const Entry* find(uint64_t id) const { return const_cast<Inside*>(this)->find(id); }
	void changed() { edition++, dirty = true; }
	/// Its facts, to change them. What a thread or get() holds is left as it was.
	Facts& hold(Entry& e) {
		before.push_back(e.f), e.f = std::make_shared<Facts>(*e.f);
		changed();
		return *e.f;
	}
	bool isShown(const Entry& e) const {
		if (e.alone) return true;
		for (const std::string& p : folderPlaces)
			if (under(e.place, p)) return true;
		return false;
	}
	void names_(Entry& e) {
		const Facts& f = *e.f;
		e.artist = bytes::fold(f.artist), e.title = bytes::fold(f.title), e.genre = bytes::fold(f.genre);
		e.hay.clear();
		const std::string* const part[6] = {&e.title, &e.artist, nullptr, &e.genre, nullptr, nullptr};
		for (int k = 0; k < 6; k++) {
			if (part[k]) e.hay += *part[k];
			else e.hay += bytes::fold(k == 2 ? f.album : k == 4 ? f.label : f.comment);
			e.line[k] = uint32_t(e.hay.size()), e.hay += '\n';
		}
		e.hay += bytes::fold(bytes::fileName(f.path));
		names++;
	}
	uint32_t add(std::shared_ptr<Facts> f, const Entry& like) {
		const uint32_t i = uint32_t(all.size());
		Entry e = like;
		e.f = std::move(f), e.place = placeOf(e.f->path), e.asked = false;
		e.shown = isShown(e);
		names_(e);
		byId[e.f->id] = i, byPlace[e.place] = i;
		all.push_back(std::move(e));
		return i;
	}
	void showAll() {
		for (Entry& e : all) e.shown = isShown(e);
		names++, changed();
	}
	void setPath(Entry& e, const std::string& path) {
		const auto i = byPlace.find(e.place);
		const uint32_t n = byId[e.f->id];
		if (i != byPlace.end() && i->second == n) byPlace.erase(i);
		hold(e).path = path;
		e.place = placeOf(path), byPlace[e.place] = n, e.shown = isShown(e);
		names_(e);
	}
	/// What a new reading of the file says; what the hand did stays.
	void retag(Entry& e, const Facts& t, const std::string& bad) {
		Facts& f = hold(e);
		// the same file come back, or only its tags written again
		const bool same = f.analysed && ((t.size == f.size && std::llabs(t.modified - f.modified) <= 2) || std::fabs(f.seconds - t.seconds) < 0.08f);
		f.title = t.title, f.artist = t.artist, f.album = t.album, f.genre = t.genre, f.label = t.label, f.comment = t.comment, f.year = t.year;
		if (!(e.hand & STARS) && t.rating) f.rating = t.rating;
		if (!(e.hand & KEY) && t.key >= 0) f.key = t.key;
		f.fileRate = t.fileRate, f.bitrate = t.bitrate, f.size = t.size, f.modified = t.modified, f.missing = false, f.bad = bad;
		if (!same) {
			if (f.analysed) {  // another sound under the same name
				if (!(e.hand & KEY)) f.key = t.key;
				if (!(e.hand & MAIN)) f.mainCue = 0.0;
			}
			f.analysed = false;
			if (t.seconds > 0.f) f.seconds = t.seconds;
			if (!f.grid.byHand && !(f.grid.bpm > 0.0 && t.grid.bpm <= 0.0)) f.grid = t.grid;
		}
		names_(e);
	}
	/// What the bench or a deck found.
	void take(Entry& e, const Facts& t) {
		Facts& f = hold(e);
		f.analysed = true, f.bad.clear(), f.missing = false, f.seconds = t.seconds, f.loudness = t.loudness, f.peak = t.peak, f.energy = t.energy;
		if (!f.fileRate) f.fileRate = t.fileRate;
		if (!f.grid.byHand) f.grid = t.grid;
		if (!(e.hand & KEY) && f.key < 0) f.key = t.key;
		if (e.moveIn) {
			// The grid of another program on an MP3: some keep the silence of the encoder, 12 to 52 ms.
			// When the sound says the same tempo and one of those distances, everything it set moves by it.
			e.moveIn = false;
			const Grid &g = t.grid, &was = f.grid;
			const std::string x = bytes::extension(f.path);
			if (g.ok() && was.ok() && g.confidence > 0.6f && std::fabs(g.bpm / was.bpm - 1.0) < 0.0002 && (x == "mp3" || x == "m4a" || x == "aac")) {
				double off = 0.0;  // of the imported beats against the attacks, near the middle
				for (double at : {0.3, 0.5, 0.7}) off += (was.snap(at * f.seconds) - g.snap(was.snap(at * f.seconds))) / 3.0;
				for (double d : {0.012, 0.02506, 0.02612, 0.0506, 0.0522})
					if (std::fabs(std::fabs(off) - d) < 0.0035) {
						f.grid.first -= off;
						if (f.mainCue > 0.0) f.mainCue = std::max(0.0, f.mainCue - off);
						for (Cue& c : f.cue)
							if (c.used) c.at = std::max(0.0, c.at - off);
						break;
					}
			}
		}
		if (!(e.hand & MAIN) && f.mainCue <= 0.0) f.mainCue = t.mainCue;
	}

	// ---------------------------------------------------------------- sorts

	const std::vector<uint32_t>& rankOf(Order& o, std::string Entry::*key) const {
		if (o.of == names && o.rank.size() == all.size()) return o.rank;
		std::vector<std::pair<uint64_t, uint32_t>> v(all.size());  // the first eight letters decide most of them
		for (uint32_t i = 0; i < all.size(); i++) {
			const std::string& s = all[i].*key;
			uint64_t h = 0;
			for (size_t k = 0; k < 8; k++) h = (h << 8) | (k < s.size() ? uint8_t(s[k]) : 0);
			v[i] = {s.empty() ? ~uint64_t(0) : h, i};  // without a name: at the end
		}
		std::sort(v.begin(), v.end(), [&](const std::pair<uint64_t, uint32_t>& a, const std::pair<uint64_t, uint32_t>& b) {
			if (a.first != b.first) return a.first < b.first;
			const int c = (all[a.second].*key).compare(all[b.second].*key);
			return c ? c < 0 : a.second < b.second;
		});
		o.rank.resize(all.size());
		uint32_t r = 0;
		for (size_t i = 0; i < v.size(); i++) {
			if (i && all[v[i].second].*key != all[v[i - 1].second].*key) r++;
			o.rank[v[i].second] = r;
		}
		o.of = names;
		return o.rank;
	}

	// ---------------------------------------------------------------- the list

	std::unique_ptr<Snapshot> snapshot() const {
		std::unique_ptr<Snapshot> s(new Snapshot);
		s->next = next, s->folders = folders, s->lists = lists;
		s->files.reserve(all.size());
		for (const Entry& e : all) s->files.push_back({e.f, e.hand, e.alone, e.moveIn});
		return s;
	}
	/// One list read. False: not whole.
	bool read(const fs::path& path, bool under2) {
#ifdef _WIN32
		FILE* f = _wfopen(path.c_str(), L"rb");
#else
		FILE* f = std::fopen(path.c_str(), "rb");
#endif
		if (!f) return false;
		std::string text;
		bytes::seek(f, 0, SEEK_END);
		const int64_t size = bytes::tell(f);
		bytes::seek(f, 0, SEEK_SET);
		text.resize(size_t(std::max<int64_t>(0, size)));
		text.resize(std::fread(&text[0], 1, text.size(), f));
		std::fclose(f);
		bool whole2 = false, head = false;
		for (size_t i = 0; i < text.size();) {
			size_t e = text.find('\n', i);
			const bool cut = e == std::string::npos;
			if (cut) e = text.size();
			json_error_t error;
			json_t* j = cut ? nullptr : json_loadb(text.data() + i, e - i, 0, &error);
			i = e + 1;
			if (!json_is_object(j)) { json_decref(j); continue; }
			if (json_object_get(j, "confluence")) {
				head = true, next = std::max(next, uint64_t(whole(j, "next", 1)));
				if (!under2 || folders.empty()) {
					folders.clear();
					json_t* a = json_object_get(j, "folders");
					for (size_t k = 0; k < json_array_size(a); k++)
						if (const char* s = json_string_value(json_array_get(a, k))) folders.push_back(s);
				}
			}
			else if (json_object_get(j, "id")) {
				Entry like;
				std::shared_ptr<Facts> t = std::make_shared<Facts>();
				fromJson(j, *t, like);
				if (t->id && !t->path.empty() && !byId.count(t->id) && !byPlace.count(placeOf(t->path))) next = std::max(next, t->id + 1), add(std::move(t), like);
			}
			else if (json_object_get(j, "list")) {
				Playlist p;
				fromJson(j, p);
				bool had = !p.id;
				for (const Playlist& q : lists) had |= q.id == p.id;
				if (!had) next = std::max(next, p.id + 1), lists.push_back(p);
			}
			else if (json_object_get(j, "end")) whole2 = head;
			json_decref(j);
		}
		return whole2;
	}

	Playlist* list(uint64_t id) {
		for (Playlist& p : lists)
			if (p.id == id) return &p;
		return nullptr;
	}

	// ---------------------------------------------------------------- the threads

	void start();
	void walkAll();
	void walkLoop();
	void walk(const Walk& w);
	void benchLoop();
	void handLoop();
	void clerkLoop();
	void feed();
};

// ================================================================ the threads

void Library::Inside::start() {
	if (walker.joinable()) return;
	walker = std::thread([this] { behind(), walkLoop(); });
	benchThread = std::thread([this] { behind(), benchLoop(); });
	for (std::thread& h : hand) h = std::thread([this] { handLoop(); });
	clerk = std::thread([this] { clerkLoop(); });
}

void Library::Inside::walkAll() {
	if (!opened || (folders.empty() && all.empty())) return;
	Walk w;
	w.whole = true, w.folders = folders;
	for (const Entry& e : all) w.known.push_back(e.f);
	{
		std::lock_guard<std::mutex> l(walkLock);
		for (size_t i = 0; i < walks.size();) {  // one that has not begun is this one
			if (walks[i].whole) walks.erase(walks.begin() + std::ptrdiff_t(i)), walking--;
			else i++;
		}
		walks.push_back(std::move(w)), walking++, walkAgain = true;
	}
	walkBell.notify_one();
	edition++;
}

void Library::Inside::walkLoop() {
	for (;;) {
		Walk w;
		{
			std::unique_lock<std::mutex> l(walkLock);
			walkBell.wait(l, [&] { return quit || !walks.empty(); });
			if (quit) return;
			w = std::move(walks.front()), walks.pop_front();
			bool other = false;
			for (const Walk& o : walks) other |= o.whole;
			walkAgain = other && w.whole;
		}
		try { walk(w); }
		catch (std::exception&) {}
		tell([](Inside& i) { i.walking--, i.edition++; });  // over once all it found is taken
	}
}

void Library::Inside::walk(const Walk& w) {
	auto stop = [&] { return quit.load(std::memory_order_relaxed) || (w.whole && walkAgain.load(std::memory_order_relaxed)); };
	struct Read { uint64_t id; Facts f; std::string bad; bool gone; };
	std::vector<Read> batch;
	double sent = clockSeconds();
	auto send = [&] {
		if (batch.empty()) return;
		auto b = std::make_shared<std::vector<Read>>(std::move(batch));
		batch.clear(), sent = clockSeconds();
		tell([b](Inside& in) {
			for (Read& r : *b) {
				if (r.id) {
					Entry* e = in.find(r.id);
					if (!e) continue;
					if (r.gone) in.hold(*e).missing = true;
					else in.retag(*e, r.f, r.bad);
				}
				else {
					if (in.byPlace.count(placeOf(r.f.path))) continue;
					std::shared_ptr<Facts> f = std::make_shared<Facts>(std::move(r.f));
					f->id = in.next++, f->added = now(), f->bad = r.bad;
					in.add(std::move(f), Entry());
				}
			}
			in.changed();
		});
	};
	auto one = [&](uint64_t id, const std::string& path) {
		Read r;
		r.id = id, r.gone = false;
		int64_t size = 0, modified = 0;
		if (!stamp(path, size, modified)) r.gone = true;
		else readTags(path, r.f, r.bad);
		if (r.gone && !id) return;
		batch.push_back(std::move(r));
		if (batch.size() >= 200 || clockSeconds() - sent > 0.4) send();
	};
	if (!w.whole) {
		for (const auto& f : w.files) {
			if (stop()) return;
			one(f.first, f.second);
		}
		return send();
	}
	// what is there
	struct There { std::string path; int64_t size, modified; };
	std::unordered_map<std::string, There> there;
	for (const std::string& root : w.folders) {
		std::error_code e;
		fs::path p;
		try { p = fs::u8path(root); }
		catch (...) { continue; }
		if (!fs::is_directory(p, e)) continue;  // a key that is not plugged in
		std::vector<fs::path> open{p};
		while (!open.empty()) {
			if (stop()) return;
			const fs::path dir = open.back();
			open.pop_back();
			fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, e), end;
			for (; !e && it != end; it.increment(e)) {
				std::string name;
				try { name = it->path().filename().u8string(); }
				catch (...) { continue; }
				if (name.empty() || name[0] == '.' || name[0] == '$' || name == "System Volume Information") continue;
				std::error_code e2;
				if (it->is_symlink(e2)) {  // a link to a file, yes; to a folder, it could go round
					if (!it->is_regular_file(e2)) continue;
				}
				else if (it->is_directory(e2)) { open.push_back(it->path()); continue; }
				if (!canRead(name)) continue;
				There t;
				try { t.path = it->path().u8string(); }
				catch (...) { continue; }
				t.path = proper(t.path);
				if (stamp(t.path, t.size, t.modified)) there.emplace(placeOf(t.path), t);
			}
		}
	}
	// against what is known
	std::unordered_set<std::string> had;
	std::vector<Known> lost;
	std::vector<std::pair<uint64_t, std::string>> again;
	for (const Known& f : w.known) {
		const std::string place = placeOf(f->path);
		had.insert(place);
		const auto t = there.find(place);
		if (t != there.end()) {
			if (t->second.size != f->size || std::llabs(t->second.modified - f->modified) > 2 || f->missing) again.push_back({f->id, t->second.path});
			continue;
		}
		int64_t size, modified;
		if (stamp(f->path, size, modified)) {  // elsewhere than in the folders, and still there
			if (f->missing || size != f->size || std::llabs(modified - f->modified) > 2) again.push_back({f->id, f->path});
			continue;
		}
		lost.push_back(f);
	}
	std::vector<There> fresh;
	for (auto& t : there)
		if (!had.count(t.first)) fresh.push_back(t.second);
	std::sort(fresh.begin(), fresh.end(), [](const There& a, const There& b) { return a.path < b.path; });
	// a file that is gone and one that is new, of the same size: it was moved, or named again
	std::unordered_multimap<int64_t, size_t> bySize;
	for (size_t i = 0; i < fresh.size(); i++) bySize.emplace(fresh[i].size, i);
	std::vector<char> taken(fresh.size(), 0);
	std::vector<std::pair<uint64_t, std::string>> moved;
	std::vector<uint64_t> missing;
	for (const Known& f : lost) {
		size_t best = fresh.size();
		int most = 0;
		const auto range = bySize.equal_range(f->size);
		for (auto i = range.first; i != range.second && f->size > 0; ++i) {
			const There& t = fresh[i->second];
			const int same = (bytes::fileName(t.path) == bytes::fileName(f->path) ? 2 : 0) + (std::llabs(t.modified - f->modified) <= 2 ? 1 : 0);
			if (!taken[i->second] && same > most) most = same, best = i->second;
		}
		if (best < fresh.size()) taken[best] = 1, moved.push_back({f->id, fresh[best].path});
		else if (!f->missing) missing.push_back(f->id);
	}
	if (stop()) return;
	if (!moved.empty() || !missing.empty())
		tell([moved, missing](Inside& in) {
			for (const auto& m : moved)
				if (Entry* e = in.find(m.first))
					if (!in.byPlace.count(placeOf(m.second))) in.setPath(*e, m.second), in.hold(*e).missing = false;
			for (uint64_t id : missing)
				if (Entry* e = in.find(id)) in.hold(*e).missing = true;
		});
	for (const auto& a : again) {
		if (stop()) return send();
		one(a.first, a.second);
	}
	for (size_t i = 0; i < fresh.size(); i++) {
		if (stop()) return send();
		if (!taken[i]) one(0, fresh[i].path);
	}
	send();
}

/// Something to do for the bench, a few files ahead.
void Library::Inside::feed() {
	if (resting || waiting.load() >= 3) return;
	if (bench >= all.size() && benchEdition == edition) return;
	if (bench >= all.size()) bench = 0;
	for (int n = 0; n < 4000 && bench < all.size() && waiting.load() < 3; n++, bench++) {
		Entry& e = all[bench];
		if (!e.shown || e.asked || e.f->analysed || e.f->missing || !e.f->bad.empty() || !e.f->size) continue;
		{
			std::unique_lock<std::mutex> l(benchLock, std::try_to_lock);
			if (!l.owns_lock()) return;  // at the next frame
			jobs.push_back({e.f->id, e.f, e.moveIn});
		}
		e.asked = true, waiting++;
		benchBell.notify_one();
	}
	if (bench >= all.size()) benchEdition = edition;
}

void Library::Inside::benchLoop() {
	for (;;) {
		Job j;
		{
			std::unique_lock<std::mutex> l(benchLock);
			onBench.clear();
			while (!quit && (jobs.empty() || benchRest || loading.load() > 0)) benchBell.wait_for(l, std::chrono::milliseconds(200));
			if (quit) return;
			j = jobs.front(), onBench = bytes::fileName(j.f->path), benchStop = false;
			if (benchRest || loading.load() > 0) continue;  // asked for in between
		}
		Track t;
		t.facts = *j.f;
		if (j.moveIn) t.facts.grid = Grid();  // found again, to compare
		std::string why;
		const int hz = j.f->fileRate >= 22050 && j.f->fileRate <= 48000 ? j.f->fileRate : 48000;  // its own: nothing to convert
		bool ok = false;
		try {
			ok = decodeFile(j.f->path, float(hz), t, why, &benchStop);
			if (ok) t.facts.analysed = false, analyse(t, &benchStop);
		}
		catch (std::exception&) { ok = false, why = "too big for the memory left"; }
		if (quit) return;
		if (benchStop) continue;  // sent away: this one waits for its turn again
		{
			std::lock_guard<std::mutex> l(benchLock);
			jobs.pop_front();
		}
		const Facts f = t.facts;
		const uint64_t id = j.id;
		if (ok && !f.analysed) why = "could not be analysed";
		const std::string path = j.f->path;
		tell([id, f, why, path](Inside& in) {
			in.waiting--;
			Entry* e = in.find(id);
			if (!e) return;
			e->asked = false;
			if (why.empty()) { in.take(*e, f); return; }
			int64_t size, modified;
			Facts& x = in.hold(*e);
			if (x.path != path) return;  // moved in between: it will be asked for again
			if (why == "not found" && !stamp(x.path, size, modified)) x.missing = true;
			else x.bad = why;
		});
	}
}

void Library::Inside::handLoop() {
	for (;;) {
		Load l;
		{
			std::unique_lock<std::mutex> k(handLock);
			handBell.wait(k, [&] { return quit || !loads.empty(); });
			if (quit) return;
			l = std::move(loads.front()), loads.pop_front();
		}
		benchStop = true;  // the disk and the processor are for this one
		std::shared_ptr<Track> t = std::make_shared<Track>();
		std::string why;
		t->facts = *l.f;
		const Facts was = *l.f;
		const bool known = was.analysed;
		bool ok = false;
		try {
			ok = decodeFile(was.path, l.rate, *t, why, &quit);
			if (ok && known) picture(*t, &quit);
			else if (ok) {
				if (l.moveIn) t->facts.grid = Grid();  // found again, to compare
				analyse(*t, &quit);
			}
		}
		catch (std::exception&) { ok = false, why = "too big for the memory left"; }
		loading--;
		if (quit) return;
		tell([t, why, ok, known, l](Inside& in) {
			if (Entry* e = in.find(l.f->id)) {
				if (ok && !known && t->facts.analysed) in.take(*e, t->facts);
				if (ok) {
					if (e->f->missing) in.hold(*e).missing = false;
					t->facts = *e->f;  // with what was done by hand while it was read
				}
				else if (why == "not found") in.hold(*e).missing = true;
				else in.hold(*e).bad = why;
			}
			if (l.done && !in.closing) l.done(ok ? std::shared_ptr<const Track>(t) : nullptr, why);
		});
	}
}

void Library::Inside::clerkLoop() {
	for (;;) {
		std::unique_ptr<Snapshot> s;
		{
			std::unique_lock<std::mutex> l(clerkLock);
			clerkBell.wait(l, [&] { return quit || toWrite; });
			if (!toWrite) return;
			s = std::move(toWrite);
		}
		if (!write(home, *s)) tell([](Inside& in) { in.dirty = true; });  // tried again later
		s.reset();
		writing = false;
	}
}

// ================================================================ what the window calls

Library::Library() : in_(new Inside) {}

Library::~Library() {
	Inside& in = *in_;
	in.quit = true, in.benchStop = true, in.walkAgain = true;
	{ std::lock_guard<std::mutex> a(in.walkLock), b(in.benchLock), c(in.handLock), d(in.clerkLock); }
	in.walkBell.notify_all(), in.benchBell.notify_all(), in.handBell.notify_all(), in.clerkBell.notify_all();
	for (std::thread* t : {&in.walker, &in.benchThread, &in.hand[0], &in.hand[1], &in.clerk})
		if (t->joinable()) t->join();
	in.closing = true;  // what was found and not taken is not lost, but nobody waits for a piece any more
	for (auto& f : in.found) f(in);
	if (in.opened && in.dirty) write(in.home, *in.snapshot());
}

void Library::open(const std::string& home) {
	Inside& in = *in_;
	if (in.opened) return;
	in.home = home;
	std::error_code e;
	fs::path dir;
	try { dir = fs::u8path(home); }
	catch (...) { return; }
	fs::create_directories(dir, e);
	const fs::path last = dir / "library.txt", old = dir / "library.old.txt";
	const bool there = fs::exists(last, e), before = fs::exists(old, e);
	if (!in.read(last, false)) {  // cut or damaged: what it lacks is taken from the one before
		if (there) fs::copy_file(last, dir / "library.damaged.txt", fs::copy_options::overwrite_existing, e);
		if (before) in.read(old, true);
		in.dirty = there || before;
	}
	for (const std::string& f : in.folders) in.folderPlaces.push_back(placeOf(f));
	for (Entry& x : in.all) x.shown = in.isShown(x);
	in.opened = true, in.edition++, in.names++;
	if (!there && !before) {  // the first time
		Search s;
		s.sorted = true, s.sort = Sort::ADDED, s.down = true, s.words = "new", newSmart("Recently added", s);
		s.words = "unplayed", newSmart("Never played", s);
		s.sort = Sort::RATING, s.words = "stars:4", newSmart("Four stars and more", s);
	}
	in.start();
	in.walkAll();
}

void Library::step() {
	Inside& in = *in_;
	in.before.clear();
	const double from = clockSeconds();
	for (;;) {  // two thousandths of a second at most, the rest at the next frame
		std::function<void(Inside&)> f;
		{
			std::unique_lock<std::mutex> l(in.box, std::try_to_lock);  // a thread is writing in it: later
			if (!l.owns_lock() || in.found.empty()) break;
			f = std::move(in.found.front()), in.found.pop_front();
		}
		f(in);
		if (clockSeconds() - from > 0.002) break;
	}
	if (!in.opened) return;
	in.feed();
	if (in.dirty && !in.writing && clockSeconds() - in.wroteAt > 4.0) {
		in.dirty = false, in.writing = true, in.wroteAt = clockSeconds();
		{
			std::lock_guard<std::mutex> l(in.clerkLock);
			in.toWrite = in.snapshot();
		}
		in.clerkBell.notify_one();
	}
}

uint32_t Library::edition() const { return in_->edition; }
const std::vector<std::string>& Library::folders() const { return in_->folders; }

void Library::addFolder(const std::string& path) {
	Inside& in = *in_;
	const std::string p = proper(path), place = placeOf(p);
	if (p.empty()) return;
	for (const std::string& f : in.folderPlaces)
		if (f == place || under(place, f)) return rescan();  // held already
	for (size_t i = 0; i < in.folders.size();) {  // the new one holds these
		if (under(in.folderPlaces[i], place)) in.folders.erase(in.folders.begin() + std::ptrdiff_t(i)), in.folderPlaces.erase(in.folderPlaces.begin() + std::ptrdiff_t(i));
		else i++;
	}
	in.folders.push_back(p), in.folderPlaces.push_back(place);
	in.showAll(), in.walkAll();
}

void Library::removeFolder(const std::string& path) {
	Inside& in = *in_;
	const std::string place = placeOf(proper(path));
	for (size_t i = 0; i < in.folders.size(); i++)
		if (in.folderPlaces[i] == place) {
			in.folders.erase(in.folders.begin() + std::ptrdiff_t(i)), in.folderPlaces.erase(in.folderPlaces.begin() + std::ptrdiff_t(i));
			in.showAll();
			in.walkAgain = true;  // a walk that goes on would bring it back
			in.walkAll();
			return;
		}
}

void Library::rescan() {
	Inside& in = *in_;
	for (Entry& e : in.all)
		if (!e.f->bad.empty() && e.f->size) in.hold(e).bad.clear();  // one more chance; an empty file: when its size changes
	in.bench = 0, in.walkAll();
}

uint64_t Library::addFile(const std::string& path) {
	Inside& in = *in_;
	const std::string p = proper(path);
	std::error_code e;
	try {
		if (fs::is_directory(fs::u8path(p), e)) return addFolder(p), 0;
	}
	catch (...) { return 0; }
	if (!canRead(p)) return 0;
	uint64_t id = 0;
	const auto had = in.byPlace.find(placeOf(p));
	if (had != in.byPlace.end()) {
		Entry& x = in.all[had->second];
		id = x.f->id;
		if (!x.shown) x.alone = x.shown = true, in.changed();
		if (!x.f->missing) return id;
	}
	else {
		std::shared_ptr<Facts> f = std::make_shared<Facts>();
		f->id = id = in.next++, f->path = p, f->title = bytes::stem(p), f->added = now();
		Entry like;
		like.alone = true;
		in.add(std::move(f), like), in.changed();
	}
	Inside::Walk w;
	w.files.push_back({id, p});
	{
		std::lock_guard<std::mutex> l(in.walkLock);
		in.walks.push_front(std::move(w)), in.walking++;
	}
	in.walkBell.notify_one();
	return id;
}

Progress Library::progress() const {
	Inside& in = *in_;
	if (in.seenAt != in.edition) {
		Progress p;
		for (const Entry& e : in.all) {
			if (!e.shown) continue;
			p.files++;
			if (!e.f->bad.empty()) p.bad++;
			else if (e.f->analysed) p.analysed++;
			else if (!e.f->missing) p.toAnalyse++;
		}
		in.seen = p, in.seenAt = in.edition;
	}
	Progress p = in.seen;
	p.scanning = in.walking.load() > 0;
	std::unique_lock<std::mutex> l(in.benchLock, std::try_to_lock);
	if (l.owns_lock()) in.seen.now = in.onBench;
	p.now = in.seen.now;
	return p;
}

void Library::rest(bool on) {
	Inside& in = *in_;
	if (in.resting == on) return;
	in.resting = on, in.benchRest = on;
	if (on) in.benchStop = true;
	in.benchBell.notify_one();
}

std::vector<uint64_t> Library::search(const Search& s) const {
	const Inside& in = *in_;
	std::vector<uint64_t> out;
	std::vector<Term> terms = termsOf(s.words);
	std::string folder = s.folder.empty() ? std::string() : placeOf(proper(s.folder)), folder2;
	const Playlist* list = nullptr;
	for (const Playlist& p : in.lists)
		if (s.list && p.id == s.list) list = &p;
	if (s.list && !list) return out;
	Sort sort = s.sort;
	bool sorted = s.sorted || s.onlyMatch, down = s.down;
	if (list && list->isSmart) {
		for (Term& t : termsOf(list->smart.words)) terms.push_back(t);
		if (!list->smart.folder.empty()) folder2 = placeOf(proper(list->smart.folder));
		if (!sorted && list->smart.sorted) sorted = true, sort = list->smart.sort, down = list->smart.down;
		list = nullptr;
	}
	if (s.onlyMatch && !s.sorted) sort = Sort::MATCH, down = false;
	// numbers first: they cost nothing
	std::stable_sort(terms.begin(), terms.end(), [](const Term& a, const Term& b) { return (a.what == Term::TEXT) < (b.what == Term::TEXT); });
	const int64_t today = now();
	std::vector<std::pair<uint32_t, float>> got;
	auto keep = [&](uint32_t i) {
		const Entry& e = in.all[i];
		if (!e.shown && !list) return;
		if (!folder.empty() && !under(e.place, folder)) return;
		if (!folder2.empty() && !under(e.place, folder2)) return;
		for (const Term& t : terms)
			if (says(t, e, today) == t.no) return;
		float m = 0.f;
		if (s.onlyMatch || (sorted && sort == Sort::MATCH)) {
			bool fits;
			m = mixes(*e.f, s, fits);
			if (s.onlyMatch && !fits) return;
		}
		got.push_back({i, m});
	};
	if (list) {
		for (uint64_t id : list->tracks) {
			const auto i = in.byId.find(id);
			if (i != in.byId.end()) keep(i->second);
		}
	}
	else {
		got.reserve(in.all.size());
		for (uint32_t i = 0; i < in.all.size(); i++) keep(i);
	}
	if (sorted || !list) {
		const std::vector<uint32_t>& artist = in.rankOf(in.artist, &Entry::artist);
		const std::vector<uint32_t>& title = in.rankOf(in.title, &Entry::title);
		const std::vector<uint32_t>* genre = sort == Sort::GENRE && sorted ? &in.rankOf(in.genre, &Entry::genre) : nullptr;
		struct Line { double by; uint64_t then; uint32_t i; };
		std::vector<Line> v(got.size());
		const double turn = down ? -1.0 : 1.0;
		constexpr double kNone = 1e18;  // what is not known comes last, both ways
		for (size_t k = 0; k < got.size(); k++) {
			const uint32_t i = got[k].first;
			const Facts& f = *in.all[i].f;
			const uint64_t name = (uint64_t(artist[i]) << 32) | title[i];
			double by = 0.0;
			switch (sorted ? sort : Sort::ARTIST) {
				case Sort::ARTIST: by = in.all[i].artist.empty() ? kNone : turn * artist[i]; break;
				case Sort::TITLE: by = in.all[i].title.empty() ? kNone : turn * title[i]; break;
				case Sort::BPM: by = f.grid.bpm > 0.0 ? turn * f.grid.bpm : kNone; break;
				case Sort::KEY: by = f.key >= 0 ? turn * (2 * wheelHour(f.key) + (wheelMinor(f.key) ? 0 : 1)) : kNone; break;
				case Sort::GENRE: by = in.all[i].genre.empty() ? kNone : turn * (*genre)[i]; break;
				case Sort::SECONDS: by = turn * f.seconds; break;
				case Sort::ENERGY: by = f.energy > 0.f ? turn * f.energy : kNone; break;
				case Sort::RATING: by = turn * f.rating; break;
				case Sort::ADDED: by = turn * double(f.added); break;
				case Sort::PLAYED: by = f.lastPlayed ? turn * double(f.lastPlayed) : kNone; break;
				case Sort::PLAYS: by = turn * f.plays; break;
				case Sort::MATCH: by = down ? got[k].second : -got[k].second; break;  // the best first
			}
			v[k] = {by, name, i};
		}
		std::sort(v.begin(), v.end(), [](const Line& a, const Line& b) { return a.by != b.by ? a.by < b.by : a.then != b.then ? a.then < b.then : a.i < b.i; });
		for (size_t k = 0; k < v.size(); k++) got[k].first = v[k].i;
	}
	else if (down) std::reverse(got.begin(), got.end());
	out.reserve(got.size());
	for (const auto& g : got) out.push_back(in.all[g.first].f->id);
	return out;
}

const Facts* Library::get(uint64_t id) const {
	const Entry* e = in_->find(id);
	return e ? e->f.get() : nullptr;
}

std::vector<std::string> Library::genres() const {
	const Inside& in = *in_;
	if (in.genresAt != in.names || in.genreList.empty()) {
		std::unordered_map<std::string, std::pair<std::string, int>> had;  // "psytrance" and "Psytrance" are one
		for (const Entry& e : in.all)
			if (e.shown && !e.genre.empty()) {
				auto& g = had[e.genre];
				if (!g.second++) g.first = e.f->genre;
			}
		std::vector<std::pair<std::string, std::string>> v;
		for (const auto& g : had) v.push_back({g.first, g.second.first});
		std::sort(v.begin(), v.end());
		in.genreList.clear();
		for (const auto& g : v) in.genreList.push_back(g.second);
		in.genresAt = in.names;
	}
	return in.genreList;
}

// ---------------------------------------------------------------- by hand

void Library::setGrid(uint64_t id, const Grid& g) {
	if (Entry* e = in_->find(id)) {
		Facts& f = in_->hold(*e);
		f.grid = g.ok() ? g : Grid();
		f.grid.byHand = g.ok();
		if (g.ok()) f.grid.confidence = 1.f;
		e->moveIn = false;
	}
}
void Library::setCue(uint64_t id, int n, const Cue& c) {
	if (n < 0 || n >= kCues) return;
	if (Entry* e = in_->find(id)) in_->hold(*e).cue[n] = c;
}
void Library::setMainCue(uint64_t id, double seconds) {
	if (Entry* e = in_->find(id)) in_->hold(*e).mainCue = seconds, e->hand |= MAIN;
}
void Library::setKey(uint64_t id, int key) {
	if (Entry* e = in_->find(id)) in_->hold(*e).key = key >= 0 && key < 24 ? key : -1, e->hand = uint8_t(key >= 0 ? e->hand | KEY : e->hand & ~KEY);
}
void Library::setRating(uint64_t id, int stars) {
	if (Entry* e = in_->find(id)) in_->hold(*e).rating = std::min(5, std::max(0, stars)), e->hand |= STARS;
}
void Library::analyseAgain(uint64_t id) {
	Inside& in = *in_;
	Entry* e = in.find(id);
	if (!e) return;
	Facts& f = in.hold(*e);
	f.analysed = false, f.bad.clear();
	if (!f.grid.byHand) f.grid = Grid();
	if (!(e->hand & KEY)) f.key = -1;
	if (!(e->hand & MAIN)) f.mainCue = 0.0;
	in.bench = std::min<size_t>(in.bench, in.byId[id]);
}

void Library::played(uint64_t id) {
	Inside& in = *in_;
	Entry* e = in.find(id);
	if (!e) return;
	Facts& f = in.hold(*e);
	f.plays++, f.lastPlayed = now();
	// a night belongs to the evening it began: until six in the morning
	const std::time_t t = std::time_t(now() - 6 * 3600);
	char day[40] = "";
	if (const std::tm* d = std::localtime(&t)) std::strftime(day, sizeof(day), "%Y-%m-%d", d);
	const std::string name = std::string("History ") + day;
	for (Playlist& p : in.lists)
		if (p.from == "History" && p.name == name) { p.tracks.push_back(id); return; }
	Playlist p;
	p.id = in.next++, p.name = name, p.from = "History", p.tracks.push_back(id);
	in.lists.push_back(p);
}

// ---------------------------------------------------------------- the playlists

const std::vector<Playlist>& Library::playlists() const { return in_->lists; }

uint64_t Library::newPlaylist(const std::string& name) {
	Playlist p;
	p.id = in_->next++, p.name = name;
	in_->lists.push_back(p), in_->changed();
	return p.id;
}
uint64_t Library::newSmart(const std::string& name, const Search& what, uint64_t id) {
	Playlist* had = id ? in_->list(id) : nullptr;
	if (!had) id = newPlaylist(name), had = in_->list(id);
	had->name = name, had->smart = what, had->smart.list = 0, had->isSmart = true;
	in_->changed();
	return id;
}
void Library::renamePlaylist(uint64_t id, const std::string& name) {
	if (Playlist* p = in_->list(id)) p->name = name, in_->changed();
}
void Library::deletePlaylist(uint64_t id) {
	auto& v = in_->lists;
	for (size_t i = 0; i < v.size(); i++)
		if (v[i].id == id) { v.erase(v.begin() + std::ptrdiff_t(i)), in_->changed(); return; }
}
void Library::putIn(uint64_t playlist, uint64_t track, int at) {
	Playlist* p = in_->list(playlist);
	if (!p || p->isSmart || !in_->find(track)) return;
	p->tracks.insert(at < 0 || at > int(p->tracks.size()) ? p->tracks.end() : p->tracks.begin() + at, track), in_->changed();
}
void Library::takeOut(uint64_t playlist, int at) {
	Playlist* p = in_->list(playlist);
	if (p && at >= 0 && at < int(p->tracks.size())) p->tracks.erase(p->tracks.begin() + at), in_->changed();
}
void Library::move(uint64_t playlist, int from, int to) {
	Playlist* p = in_->list(playlist);
	const int n = p ? int(p->tracks.size()) : 0;
	if (from < 0 || from >= n || to < 0 || to >= n || from == to) return;
	const auto b = p->tracks.begin();
	if (from < to) std::rotate(b + from, b + from + 1, b + to + 1);
	else std::rotate(b + to, b + from, b + from + 1);
	in_->changed();
}

std::string Library::import(const std::string& path) {
	Inside& in = *in_;
	Imported m;
	std::string why;
	try {
		if (!readCollection(path, m, why)) return why;
	}
	catch (std::exception&) { return "This file is damaged"; }
	// by their names, for a collection that comes from another computer
	std::unordered_multimap<std::string, uint32_t> byName;
	for (uint32_t i = 0; i < in.all.size(); i++) byName.emplace(bytes::fold(bytes::fileName(in.all[i].f->path)), i);
	std::vector<uint64_t> id(m.pieces.size(), 0);
	Inside::Walk w;
	int fresh = 0, grids = 0, cues = 0, left = 0;
	for (size_t k = 0; k < m.pieces.size(); k++) {
		Imported::Piece& p = m.pieces[k];
		p.facts.path = proper(p.facts.path);
		const auto had = in.byPlace.find(placeOf(p.facts.path));
		uint32_t at = had == in.byPlace.end() ? ~0u : had->second;
		if (at == ~0u) {
			const auto r = byName.equal_range(bytes::fold(bytes::fileName(p.facts.path)));
			for (auto i = r.first; i != r.second && at == ~0u; ++i) {
				const Facts& f = *in.all[i->second].f;
				if (p.facts.seconds <= 0.f || f.seconds <= 0.f || std::fabs(f.seconds - p.facts.seconds) < 2.f) at = i->second;
			}
		}
		if (at == ~0u) {
			if (!canRead(p.facts.path)) { left++; continue; }
			std::shared_ptr<Facts> f = std::make_shared<Facts>();
			f->id = in.next++, f->path = p.facts.path, f->added = p.facts.added ? p.facts.added : now(), f->seconds = p.facts.seconds;
			f->title = p.facts.title.empty() ? bytes::stem(f->path) : p.facts.title, f->artist = p.facts.artist, f->album = p.facts.album, f->genre = p.facts.genre, f->label = p.facts.label;
			f->comment = p.facts.comment, f->year = p.facts.year;
			Entry like;
			like.alone = true;
			w.files.push_back({f->id, f->path});
			at = in.add(std::move(f), like), fresh++;
		}
		Entry& e = in.all[at];
		Facts& f = in.hold(e);
		const Facts& t = p.facts;
		id[k] = f.id;
		if (!e.shown) e.alone = e.shown = true;
		if (t.grid.byHand) {
			f.grid = t.grid, grids++;
			e.moveIn = true, f.analysed = false;  // the sound is compared with it once
		}
		else if (t.grid.bpm > 0.0 && !f.grid.ok()) f.grid = t.grid;
		if (t.key >= 0 && !(e.hand & KEY)) f.key = t.key, e.hand |= KEY;
		if (t.rating && !(e.hand & STARS)) f.rating = t.rating, e.hand |= STARS;
		if (t.mainCue > 0.0 && !(e.hand & MAIN)) f.mainCue = t.mainCue, e.hand |= MAIN;
		f.plays = std::max(f.plays, t.plays), f.lastPlayed = std::max(f.lastPlayed, t.lastPlayed);
		if (t.added && (!f.added || t.added < f.added)) f.added = t.added;
		for (int n = 0; n < kCues && p.cues; n++)
			if (t.cue[n].used) f.cue[n] = t.cue[n], cues++;
	}
	int lists = 0;
	for (const Imported::List& l : m.lists) {
		std::vector<uint64_t> tracks;
		for (int i : l.pieces)
			if (id[size_t(i)]) tracks.push_back(id[size_t(i)]);
		if (tracks.empty()) continue;
		lists++;
		Playlist* p = nullptr;
		for (Playlist& q : in.lists)
			if (q.from == m.from && q.name == l.name) p = &q;  // the same one, read again
		if (!p) {
			in.lists.push_back(Playlist());
			p = &in.lists.back(), p->id = in.next++, p->name = l.name, p->from = m.from;
		}
		p->tracks = tracks;
	}
	in.names++, in.bench = 0, in.changed();
	if (!w.files.empty()) {
		{
			std::lock_guard<std::mutex> l(in.walkLock);
			in.walks.push_back(std::move(w)), in.walking++;
		}
		in.walkBell.notify_one();
	}
	auto many = [](int n, const char* what) { return std::to_string(n) + " " + what + (n == 1 ? "" : "s"); };
	std::string s = m.from + ": " + many(int(m.pieces.size()) - left, "track") + " (" + std::to_string(fresh) + " new), " + many(lists, "playlist");
	if (m.from != "M3U") s += ", " + many(grids, "grid") + ", " + many(cues, "cue");
	if (left) s += ", " + std::to_string(left) + " left out: not music this library reads";
	return s;
}

std::string Library::exportM3u(uint64_t playlist, const std::string& path) const {
	const Inside& in = *in_;
	const Playlist* p = nullptr;
	for (const Playlist& q : in.lists)
		if (q.id == playlist) p = &q;
	if (!p) return "No such playlist";
	std::vector<uint64_t> tracks = p->tracks;
	if (p->isSmart) {
		Search s;
		s.list = playlist, tracks = search(s);
	}
	std::string t = "#EXTM3U\n";
	int n = 0;
	for (uint64_t id : tracks)
		if (const Facts* f = get(id)) {
			std::string shown = f->shown();
			std::replace(shown.begin(), shown.end(), '\n', ' ');
			t += "#EXTINF:" + std::to_string(int(std::lround(f->seconds))) + "," + shown + "\n" + f->path + "\n", n++;
		}
	FILE* f = nullptr;
	try {
#ifdef _WIN32
		f = _wfopen(fs::u8path(path).c_str(), L"wb");
#else
		f = std::fopen(path.c_str(), "wb");
#endif
	}
	catch (...) {}
	if (!f) return "The file cannot be written there";
	const bool ok = std::fwrite(t.data(), 1, t.size(), f) == t.size();
	if (std::fclose(f) || !ok) return "The disk refused the file";
	return std::to_string(n) + (n == 1 ? " track written" : " tracks written");
}

void Library::load(uint64_t id, float rate, std::function<void(std::shared_ptr<const Track>, const std::string& why)> done) {
	Inside& in = *in_;
	const Entry* e = in.find(id);
	if (!e) {
		in.tell([done](Inside& i) { if (done && !i.closing) done(nullptr, "not in the library"); });
		return;
	}
	in.start();
	in.loading++;
	{
		std::lock_guard<std::mutex> l(in.handLock);
		in.loads.push_back({e->f, e->moveIn, rate, std::move(done)});
	}
	in.handBell.notify_one();
}

}  // namespace confluence
