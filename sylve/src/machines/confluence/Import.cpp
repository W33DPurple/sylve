// CONFLUENCE: the collections of other programs. Their files are read, never written.
#include "Import.hpp"
#include "Bytes.hpp"
#include <algorithm>
#include <map>
#include <unordered_map>

namespace confluence {
namespace {

// ---------------------------------------------------------------- just enough XML

/// One tag after the other, the text between them passed: neither program writes any there.
struct Xml {
	const std::string& s;
	size_t at = 0;
	std::string name;
	bool closes = false, alone = false;  // </x>, <x/>
	std::vector<std::pair<std::string, std::string>> with;
	explicit Xml(const std::string& text) : s(text) {}
	static std::string plain(const std::string& t) {
		if (t.find('&') == std::string::npos) return t;
		std::string o;
		for (size_t i = 0; i < t.size(); i++) {
			const size_t e = t[i] == '&' ? t.find(';', i) : std::string::npos;
			if (e == std::string::npos || e - i > 10) { o += t[i]; continue; }
			const std::string n = t.substr(i + 1, e - i - 1);
			if (n == "amp") o += '&';
			else if (n == "lt") o += '<';
			else if (n == "gt") o += '>';
			else if (n == "quot") o += '"';
			else if (n == "apos") o += '\'';
			else if (n.size() > 1 && n[0] == '#') {
				uint32_t c = 0;
				const bool hex = n[1] == 'x' || n[1] == 'X';
				for (size_t k = hex ? 2 : 1; k < n.size() && c < 0x110000; k++) {
					const char d = n[k];
					const int v = d >= '0' && d <= '9' ? d - '0' : hex && (d | 32) >= 'a' && (d | 32) <= 'f' ? (d | 32) - 'a' + 10 : 0;
					c = c * (hex ? 16 : 10) + uint32_t(v);
				}
				if (c >= 32 && c < 0x110000 && !(c >= 0xD800 && c < 0xE000)) bytes::put(o, c);
			}
			else { o += t[i]; continue; }
			i = e;
		}
		return o;
	}
	bool next() {
		for (;;) {
			at = s.find('<', at);
			if (at == std::string::npos) return false;
			if (s.compare(at, 4, "<!--") == 0) {
				at = s.find("-->", at);
				if (at == std::string::npos) return false;
				continue;
			}
			if (at + 1 < s.size() && (s[at + 1] == '?' || s[at + 1] == '!')) { at++; continue; }
			break;
		}
		size_t i = at + 1;
		closes = i < s.size() && s[i] == '/';
		if (closes) i++;
		const size_t n = i;
		auto blank = [&](size_t k) { return s[k] == ' ' || s[k] == '\t' || s[k] == '\r' || s[k] == '\n'; };
		while (i < s.size() && !blank(i) && s[i] != '>' && s[i] != '/') i++;
		name.assign(s, n, i - n), with.clear(), alone = false;
		while (i < s.size() && s[i] != '>') {
			if (blank(i)) { i++; continue; }
			if (s[i] == '/') { alone = true, i++; continue; }
			const size_t k = i;
			while (i < s.size() && s[i] != '=' && s[i] != '>' && !blank(i)) i++;
			const std::string key = s.substr(k, i - k);
			while (i < s.size() && blank(i)) i++;
			if (i >= s.size() || s[i] != '=') continue;
			i++;
			while (i < s.size() && blank(i)) i++;
			if (i >= s.size() || (s[i] != '"' && s[i] != '\'')) continue;
			const size_t e = s.find(s[i], i + 1);
			if (e == std::string::npos) { at = s.size(); return false; }
			with.emplace_back(key, plain(s.substr(i + 1, e - i - 1)));
			i = e + 1;
		}
		at = i < s.size() ? i + 1 : s.size();
		return true;
	}
	const std::string& get(const char* key) const {
		static const std::string none;
		for (const auto& w : with)
			if (w.first == key) return w.second;
		return none;
	}
	double number(const char* key, double none = 0.0) const { return real(get(key), none); }
	/// Not strtod: it follows the language of the system.
	static double real(const std::string& t, double none) {
		double v = 0.0, unit = 0.0;
		bool any = false, minus = false;
		for (char c : t) {
			if (c == '-' && !any) minus = true;
			else if (c >= '0' && c <= '9') any = true, unit > 0.0 ? (v += (c - '0') * unit, unit *= 0.1) : (v = 10.0 * v + (c - '0'));
			else if ((c == '.' || c == ',') && unit == 0.0) unit = 0.1;
			else if (any) break;
		}
		return any ? (minus ? -v : v) : none;
	}
};

/// "2019/5/3", "2019-05-03": noon of that day, Unix time.
int64_t day(const std::string& t) {
	int v[3] = {}, k = 0;
	for (char c : t) {
		if (c >= '0' && c <= '9') v[k] = 10 * v[k] + (c - '0');
		else if (++k > 2) break;
		if (v[k > 2 ? 2 : k] > 100000) return 0;
	}
	if (v[0] < 1970 || v[0] > 2200 || v[1] < 1 || v[1] > 12 || v[2] < 1 || v[2] > 31) return 0;
	const int y = v[0] - (v[1] <= 2), era = y / 400, yoe = y - era * 400, doy = (153 * (v[1] + (v[1] > 2 ? -3 : 9)) + 2) / 5 + v[2] - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return (int64_t(era) * 146097 + doe - 719468) * 86400 + 43200;
}
/// The bar line nearest the start of the file, from any other one.
double early(double at, double bpm) {
	const double bar = 240.0 / bpm;
	const double f = at - std::floor(at / bar) * bar;
	return f > bar - 0.02 ? f - bar : f;
}
void letters(std::string& s, size_t most) {
	std::string o;
	size_t n = 0;
	for (size_t i = 0; i < s.size() && n < most; n++) {
		const size_t was = i;
		bytes::next(s, i);
		o.append(s, was, i - was);
	}
	s = bytes::clean(o);
}

/// Nested folders and lists, both programs the same way: "Folder / Name".
struct Folders {
	std::vector<std::string> open;
	std::string path(const std::string& name) const {
		std::string s;
		for (const std::string& f : open)
			if (!f.empty()) s += f + " / ";
		return s + name;
	}
};

// ---------------------------------------------------------------- Traktor

/// "C:" "/:Users/:me/:Music/:" "a.mp3".
std::string traktorPath(const std::string& volume, const std::string& dir, const std::string& file) {
	std::string d;
	for (size_t i = 0; i < dir.size(); i++) {
		if (dir[i] == '/' && i + 1 < dir.size() && dir[i + 1] == ':') d += '/', i++;
		else d += dir[i];
	}
	if (volume.size() == 2 && volume[1] == ':') return volume + d + file;  // Windows; on a Mac the path is whole without its volume
	return d + file;
}
std::string traktorKey(const std::string& volume, const std::string& dir, const std::string& file) { return volume + dir + file; }

void traktor(const std::string& text, Imported& out) {
	out.from = "Traktor";
	Xml x(text);
	std::unordered_map<std::string, int> byKey;
	Folders folders;
	Imported::Piece p;
	std::string key;
	double gridAt = -1.0, load = -1.0;
	bool inCollection = false, inPiece = false, inList = false, hasGrid = false;
	std::vector<char> nodes;  // of each open NODE: is it a folder
	while (x.next()) {
		if (x.name == "COLLECTION") inCollection = !x.closes;
		else if (inCollection && x.name == "ENTRY") {
			if (!x.closes) {
				p = Imported::Piece(), key.clear(), gridAt = load = -1.0, hasGrid = false, inPiece = true;
				p.facts.title = bytes::clean(x.get("TITLE")), p.facts.artist = bytes::clean(x.get("ARTIST"));
			}
			if ((x.closes || x.alone) && inPiece) {
				inPiece = false;
				Facts& f = p.facts;
				if (f.path.empty()) continue;
				if (f.grid.bpm > 0.0 && hasGrid) f.grid.first = early(gridAt, f.grid.bpm), f.grid.confidence = 1.f, f.grid.byHand = true;
				if (load >= 0.0) f.mainCue = load;
				byKey[key] = int(out.pieces.size());
				out.pieces.push_back(p);
			}
		}
		else if (inPiece && !x.closes) {
			Facts& f = p.facts;
			if (x.name == "LOCATION") f.path = traktorPath(x.get("VOLUME"), x.get("DIR"), x.get("FILE")), key = traktorKey(x.get("VOLUME"), x.get("DIR"), x.get("FILE"));
			else if (x.name == "ALBUM") f.album = bytes::clean(x.get("TITLE"));
			else if (x.name == "INFO") {
				f.genre = bytes::clean(x.get("GENRE")), f.label = bytes::clean(x.get("LABEL")), f.comment = bytes::clean(x.get("COMMENT"));
				f.plays = int(x.number("PLAYCOUNT")), f.rating = std::min(5, int(x.number("RANKING") / 51.0 + 0.5)), f.seconds = float(x.number("PLAYTIME_FLOAT", x.number("PLAYTIME")));
				f.lastPlayed = day(x.get("LAST_PLAYED")), f.added = day(x.get("IMPORT_DATE")), f.year = int(x.number("RELEASE_DATE"));
				f.key = bytes::keyOf(x.get("KEY"));
			}
			else if (x.name == "TEMPO") f.grid.bpm = x.number("BPM");
			else if (x.name == "MUSICAL_KEY") {
				const int k = int(x.number("VALUE", -1.0));
				if (k >= 0 && k < 24) f.key = k;
			}
			else if (x.name == "CUE_V2") {
				const int type = int(x.number("TYPE")), n = int(x.number("HOTCUE", -1.0));
				const double at = x.number("START") * 0.001, len = x.number("LEN") * 0.001;
				if (type == 4) {
					if (!hasGrid) gridAt = at, hasGrid = true;
				}
				else {
					if (type == 3) load = at;
					if (n >= 0 && n < kCues && !f.cue[n].used) {
						Cue& c = f.cue[n];
						c.used = true, c.at = at, c.len = type == 5 ? len : 0.0, c.colour = uint8_t(n), c.name = x.get("NAME");
						if (c.name == "n.n." || c.name == "AutoGrid" || c.name == "Beat Marker") c.name.clear();
						letters(c.name, 15), p.cues = true;
					}
				}
			}
		}
		else if (!inCollection && x.name == "NODE") {
			if (x.closes) {
				if (!nodes.empty() && nodes.back() && !folders.open.empty()) folders.open.pop_back();
				if (!nodes.empty()) nodes.pop_back();
				inList = false;
			}
			else {
				const std::string n = x.get("NAME");
				const bool folder = x.get("TYPE") == "FOLDER";
				if (folder && !x.alone) folders.open.push_back(n == "$ROOT" ? std::string() : n);
				else if (x.get("TYPE") == "PLAYLIST" && n != "_LOOPS" && n != "_RECORDINGS") out.lists.push_back({folders.path(n), {}}), inList = true;
				if (!x.alone) nodes.push_back(folder);
			}
		}
		else if (inList && !x.closes && x.name == "PRIMARYKEY" && !out.lists.empty()) {
			const auto i = byKey.find(x.get("KEY"));
			if (i != byKey.end()) out.lists.back().pieces.push_back(i->second);
		}
	}
}

// ---------------------------------------------------------------- rekordbox

/// file://localhost/C:/Music/a%20b.mp3
std::string fromUri(const std::string& uri) {
	std::string s = uri;
	if (s.compare(0, 7, "file://") == 0) {
		s = s.substr(7);
		if (s.compare(0, 9, "localhost") == 0) s = s.substr(9);
		else if (!s.empty() && s[0] != '/') s = "//" + s;  // of another computer
		std::string o;
		auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; };
		for (size_t i = 0; i < s.size(); i++) {
			if (s[i] == '%' && i + 2 < s.size() && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0) o += char(hex(s[i + 1]) * 16 + hex(s[i + 2])), i += 2;
			else o += s[i];
		}
		s = o;
	}
	if (s.size() > 3 && s[0] == '/' && s[2] == ':') s = s.substr(1);  // "/C:/"
	return s;
}
/// 0-7, by the hue: red first, then around the wheel.
uint8_t colourOf(double r, double g, double b) {
	const double top = std::max(r, std::max(g, b)), low = std::min(r, std::min(g, b)), d = top - low;
	if (d < 1.0) return 0;
	double h = top == r ? (g - b) / d : top == g ? 2.0 + (b - r) / d : 4.0 + (r - g) / d;
	if (h < 0.0) h += 6.0;
	return uint8_t(int(h / 6.0 * 8.0 + 0.5) % 8);
}

void rekordbox(const std::string& text, Imported& out) {
	out.from = "rekordbox";
	Xml x(text);
	std::unordered_map<std::string, int> byId, byPlace;
	Folders folders;
	Imported::Piece p;
	std::string id, place;
	struct Stretch { double at, bpm; int beat; };
	std::vector<Stretch> tempo;
	double memory = -1.0;
	bool inCollection = false, inPiece = false, byLocation = false;
	int list = -1;
	std::vector<char> nodes;
	while (x.next()) {
		if (x.name == "COLLECTION") inCollection = !x.closes;
		else if (inCollection && x.name == "TRACK") {
			if (!x.closes) {
				p = Imported::Piece(), tempo.clear(), memory = -1.0, inPiece = true;
				Facts& f = p.facts;
				id = x.get("TrackID"), place = x.get("Location"), f.path = fromUri(place);
				f.title = bytes::clean(x.get("Name")), f.artist = bytes::clean(x.get("Artist")), f.album = bytes::clean(x.get("Album")), f.genre = bytes::clean(x.get("Genre"));
				f.label = bytes::clean(x.get("Label")), f.comment = bytes::clean(x.get("Comments")), f.year = int(x.number("Year")), f.plays = int(x.number("PlayCount"));
				f.seconds = float(x.number("TotalTime")), f.added = day(x.get("DateAdded")), f.key = bytes::keyOf(x.get("Tonality")), f.grid.bpm = x.number("AverageBpm");
				const double r = x.number("Rating");
				f.rating = std::min(5, int(r > 5.0 ? r / 51.0 + 0.5 : r));
			}
			if ((x.closes || x.alone) && inPiece) {
				inPiece = false;
				Facts& f = p.facts;
				if (!tempo.empty()) {  // the stretch that lasts longest
					size_t best = 0;
					double most = -1.0, low = 1e9, high = 0.0;
					for (size_t i = 0; i < tempo.size(); i++) {
						const double lasts = (i + 1 < tempo.size() ? tempo[i + 1].at : std::max<double>(f.seconds, tempo[i].at + 1.0)) - tempo[i].at;
						low = std::min(low, tempo[i].bpm), high = std::max(high, tempo[i].bpm);
						if (lasts > most) most = lasts, best = i;
					}
					const Stretch& t = tempo[best];
					const bool one = high < 1.004 * low;
					f.grid.bpm = t.bpm, f.grid.first = early(t.at - (t.beat - 1) * 60.0 / t.bpm, t.bpm), f.grid.confidence = one ? 1.f : 0.25f, f.grid.byHand = one;
				}
				if (memory >= 0.0) f.mainCue = memory;
				if (f.path.empty()) continue;
				byId[id] = byPlace[place] = int(out.pieces.size());
				out.pieces.push_back(p);
			}
		}
		else if (inPiece && !x.closes && x.name == "TEMPO") {
			const double bpm = x.number("Bpm");
			if (bpm > 20.0 && bpm < 500.0) tempo.push_back({x.number("Inizio"), bpm, std::max(1, int(x.number("Battito", 1.0)))});
		}
		else if (inPiece && !x.closes && x.name == "POSITION_MARK") {
			const int type = int(x.number("Type")), n = int(x.number("Num", -1.0));
			const double at = x.number("Start"), end = x.number("End");
			if (n < 0) {
				if (type == 0 && (memory < 0.0 || at < memory)) memory = at;
				continue;
			}
			Facts& f = p.facts;
			if (n >= kCues || f.cue[n].used) continue;
			Cue& c = f.cue[n];
			c.used = true, c.at = at, c.len = type == 4 && end > at ? end - at : 0.0, c.name = x.get("Name");
			c.colour = x.get("Red").empty() ? uint8_t(n) : colourOf(x.number("Red"), x.number("Green"), x.number("Blue"));
			letters(c.name, 15), p.cues = true;
		}
		else if (!inCollection && x.name == "NODE") {
			if (x.closes) {
				if (!nodes.empty() && nodes.back() && !folders.open.empty()) folders.open.pop_back();
				if (!nodes.empty()) nodes.pop_back();
				list = -1;
			}
			else {
				const bool folder = x.get("Type") == "0";
				const std::string n = x.get("Name");
				if (folder && !x.alone) folders.open.push_back(nodes.empty() && n == "ROOT" ? std::string() : n);
				else if (!folder) list = int(out.lists.size()), out.lists.push_back({folders.path(n), {}}), byLocation = x.get("KeyType") == "1";
				if (!x.alone) nodes.push_back(folder);
				else if (!folder) list = -1;
			}
		}
		else if (!inCollection && list >= 0 && !x.closes && x.name == "TRACK") {
			const auto& m = byLocation ? byPlace : byId;
			const auto i = m.find(x.get("Key"));
			if (i != m.end()) out.lists[size_t(list)].pieces.push_back(i->second);
		}
	}
}

// ---------------------------------------------------------------- M3U

void m3u(const std::string& path, const std::string& text, Imported& out) {
	out.from = "M3U";
	const std::string folder = bytes::folderOf(path);
	Imported::List list;
	list.name = bytes::stem(path);
	std::string shown;
	double seconds = 0.0;
	std::map<std::string, int> had;
	for (size_t i = 0; i < text.size();) {
		size_t e = text.find_first_of("\r\n", i);
		if (e == std::string::npos) e = text.size();
		std::string line = bytes::clean(text.substr(i, e - i));
		i = e + 1;
		if (line.empty()) continue;
		if (line[0] == '#') {
			if (line.compare(0, 8, "#EXTINF:") == 0) {
				const size_t c = line.find(',');
				seconds = Xml::real(line.substr(8), 0.0), shown = c == std::string::npos ? std::string() : bytes::clean(line.substr(c + 1));
			}
			continue;
		}
		if (line.compare(0, 5, "http:") == 0 || line.compare(0, 6, "https:") == 0) { shown.clear(); continue; }
		std::string p = line.compare(0, 7, "file://") == 0 ? fromUri(line) : line;
		const bool whole = p[0] == '/' || p[0] == '\\' || (p.size() > 1 && p[1] == ':');
		if (!whole) p = folder + "/" + p;
		try { p = std::filesystem::u8path(p).lexically_normal().u8string(); }
		catch (...) { continue; }
		const auto h = had.emplace(p, int(out.pieces.size()));
		if (h.second) {
			Imported::Piece piece;
			piece.facts.path = p, piece.facts.seconds = float(std::max(0.0, seconds));
			const size_t cut = shown.find(" - ");
			if (cut != std::string::npos) piece.facts.artist = shown.substr(0, cut), piece.facts.title = shown.substr(cut + 3);
			else piece.facts.title = shown;
			out.pieces.push_back(piece);
		}
		list.pieces.push_back(h.first->second);
		shown.clear(), seconds = 0.0;
	}
	out.lists.push_back(list);
}

}  // namespace

bool readCollection(const std::string& path, Imported& out, std::string& why) {
	std::string text;
	{
		bytes::In in(path);
		if (!in) return why = "The file cannot be opened", false;
		if (in.size > (int64_t(1) << 30)) return why = "The file is too big", false;
		const std::vector<uint8_t> b = in.part(0, in.size, int64_t(1) << 30);
		if (b.size() >= 2 && ((b[0] == 0xFF && b[1] == 0xFE) || (b[0] == 0xFE && b[1] == 0xFF))) text = bytes::fromUtf16(b.data() + 2, b.size() - 2, b[0] == 0xFE);
		else {
			const size_t from = b.size() >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF ? 3 : 0;
			text = bytes::fromLatin(b.data() + from, b.size() - from);
		}
	}
	const std::string e = bytes::extension(path), head = text.substr(0, 4096);
	if (head.find("<NML") != std::string::npos) traktor(text, out);
	else if (head.find("<DJ_PLAYLISTS") != std::string::npos) rekordbox(text, out);
	else if (e == "m3u" || e == "m3u8" || head.compare(0, 7, "#EXTM3U") == 0) m3u(path, text, out);
	else return why = "Not a list of Traktor, rekordbox or M3U", false;
	if (out.pieces.empty()) return why = "No track in this file", false;
	return true;
}

}  // namespace confluence
