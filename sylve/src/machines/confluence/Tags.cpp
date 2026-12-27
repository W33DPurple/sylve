// CONFLUENCE: what a file says of itself. ID3 v1 and v2 (MP3, and the chunks of WAV and AIFF),
// Vorbis comments (FLAC, OGG), MP4's atoms, LIST INFO, APE; its cover, its length, its rate.
// Every size read in a file is checked against the file. Nothing is ever written.
#include "Codecs.hpp"
#include "Library.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sys/stat.h>
#include <sys/types.h>

namespace confluence {

using bytes::In;

// ---------------------------------------------------------------- a key, however it is written

int bytes::keyOf(const std::string& text) {
	std::string s;
	for (size_t i = 0; i < text.size();) {
		const uint32_t c = next(text, i);
		if (c == 0x266F) s += '#';
		else if (c == 0x266D) s += 'b';
		else foldLetter(c, s);
	}
	const std::string raw = clean(text);
	std::string t;
	for (char c : s)
		if (c != ' ' && c != '-' && c != '_' && c != '.') t += c;
	if (t.empty()) return -1;
	if (t[0] >= '0' && t[0] <= '9') {  // the wheel: 8A (minor), 8B; Open Key: 1m, 1d
		size_t i = 0;
		int n = 0;
		while (i < t.size() && i < 2 && t[i] >= '0' && t[i] <= '9') n = 10 * n + (t[i++] - '0');
		if (n < 1 || n > 12 || i >= t.size()) return -1;
		const char c = t[i];
		if (c != 'a' && c != 'b' && c != 'm' && c != 'd') return -1;
		if (c == 'm' || c == 'd') n = (n + 6) % 12 + 1;  // 1m = 8A
		const bool minor = c == 'a' || c == 'm';
		for (int k = 0; k < 24; k++)
			if (wheelHour(k) == n && wheelMinor(k) == minor) return k;
		return -1;
	}
	static const int note[7] = {9, 11, 0, 2, 4, 5, 7};  // A to G
	if (t[0] < 'a' || t[0] > 'g') return -1;
	int n = note[t[0] - 'a'];
	size_t i = 1;
	if (t.compare(i, 5, "sharp") == 0) n++, i += 5;
	else if (t.compare(i, 4, "flat") == 0) n--, i += 4;
	else if (i < t.size() && t[i] == '#') n++, i++;
	else if (i < t.size() && t[i] == 'b') n--, i++;
	n = (n + 12) % 12;
	const std::string rest = t.substr(i);
	if (rest.empty() || rest == "maj" || rest == "major" || rest == "dur") return n;
	if (rest == "m") return !raw.empty() && raw.back() == 'M' ? n : 12 + n;  // "AM" is written for major
	if (rest == "min" || rest == "minor" || rest == "moll") return 12 + n;
	return -1;
}

namespace {

// ---------------------------------------------------------------- what is gathered

struct Bag {
	std::string title, artist, album, genre, label, comment;
	int year = 0, rating = -1, key = -1;
	double bpm = 0.0;
	std::vector<uint8_t>* cover = nullptr;  // asked for
	int coverRank = 0;
};

void take(std::string& to, const std::string& s) {
	if (to.empty()) to = bytes::clean(bytes::isUtf8(s) ? s : bytes::fromLatin(reinterpret_cast<const uint8_t*>(s.data()), s.size()));
}
void takeYear(Bag& b, const std::string& s) {
	if (b.year) return;
	for (size_t i = 0; i + 4 <= s.size(); i++) {
		int y = 0, k = 0;
		for (; k < 4 && s[i + size_t(k)] >= '0' && s[i + size_t(k)] <= '9'; k++) y = 10 * y + (s[i + size_t(k)] - '0');
		if (k == 4 && y >= 1900 && y < 2100) { b.year = y; return; }
	}
}
void takeBpm(Bag& b, std::string s) {
	if (b.bpm > 0.0) return;
	std::replace(s.begin(), s.end(), ',', '.');
	double v = 0.0, unit = 0.0;
	bool any = false;
	for (char c : bytes::clean(s)) {  // not strtod: it follows the language of the system
		if (c >= '0' && c <= '9') any = true, unit > 0.0 ? (v += (c - '0') * unit, unit *= 0.1) : (v = 10.0 * v + (c - '0'));
		else if (c == '.' && unit == 0.0) unit = 0.1;
		else break;
	}
	while (v > 1000.0) v /= 10.0;  // "12800"
	if (any && v >= 30.0 && v <= 400.0) b.bpm = v;
}
void takeKey(Bag& b, const std::string& s) {
	if (b.key < 0) b.key = bytes::keyOf(s);
}
void takeCover(Bag& b, const uint8_t* p, size_t n, int rank) {  // the front one before the others
	if (!b.cover || rank <= b.coverRank || n < 16) return;
	const bool jpeg = p[0] == 0xFF && p[1] == 0xD8, png = p[0] == 0x89 && p[1] == 'P' && p[2] == 'N' && p[3] == 'G';
	if (jpeg || png) b.cover->assign(p, p + n), b.coverRank = rank;
}

const char* const kGenres[] = {
	"Blues", "Classic Rock", "Country", "Dance", "Disco", "Funk", "Grunge", "Hip-Hop", "Jazz", "Metal", "New Age", "Oldies", "Other", "Pop", "R&B", "Rap",
	"Reggae", "Rock", "Techno", "Industrial", "Alternative", "Ska", "Death Metal", "Pranks", "Soundtrack", "Euro-Techno", "Ambient", "Trip-Hop", "Vocal",
	"Jazz+Funk", "Fusion", "Trance", "Classical", "Instrumental", "Acid", "House", "Game", "Sound Clip", "Gospel", "Noise", "Alternative Rock", "Bass",
	"Soul", "Punk", "Space", "Meditative", "Instrumental Pop", "Instrumental Rock", "Ethnic", "Gothic", "Darkwave", "Techno-Industrial", "Electronic",
	"Pop-Folk", "Eurodance", "Dream", "Southern Rock", "Comedy", "Cult", "Gangsta", "Top 40", "Christian Rap", "Pop/Funk", "Jungle", "Native American",
	"Cabaret", "New Wave", "Psychedelic", "Rave", "Showtunes", "Trailer", "Lo-Fi", "Tribal", "Acid Punk", "Acid Jazz", "Polka", "Retro", "Musical",
	"Rock & Roll", "Hard Rock", "Folk", "Folk-Rock", "National Folk", "Swing", "Fast Fusion", "Bebop", "Latin", "Revival", "Celtic", "Bluegrass",
	"Avantgarde", "Gothic Rock", "Progressive Rock", "Psychedelic Rock", "Symphonic Rock", "Slow Rock", "Big Band", "Chorus", "Easy Listening", "Acoustic",
	"Humour", "Speech", "Chanson", "Opera", "Chamber Music", "Sonata", "Symphony", "Booty Bass", "Primus", "Porn Groove", "Satire", "Slow Jam", "Club",
	"Tango", "Samba", "Folklore", "Ballad", "Power Ballad", "Rhythmic Soul", "Freestyle", "Duet", "Punk Rock", "Drum Solo", "A Cappella", "Euro-House",
	"Dance Hall", "Goa", "Drum & Bass", "Club-House", "Hardcore", "Terror", "Indie", "BritPop", "Afro-Punk", "Polsk Punk", "Beat", "Christian Gangsta Rap",
	"Heavy Metal", "Black Metal", "Crossover", "Contemporary Christian", "Christian Rock", "Merengue", "Salsa", "Thrash Metal", "Anime", "JPop", "Synthpop"};
constexpr int kGenreCount = int(sizeof(kGenres) / sizeof(kGenres[0]));

/// "(31)", "31", "(31)Psytrance", "Goa".
std::string genreOf(const std::string& s) {
	const std::string t = bytes::clean(s);
	size_t i = !t.empty() && t[0] == '(' ? 1 : 0;
	int n = 0, digits = 0;
	while (i < t.size() && t[i] >= '0' && t[i] <= '9' && digits < 4) n = 10 * n + (t[i++] - '0'), digits++;
	if (!digits) return t;
	if (t[0] == '(') {
		if (i >= t.size() || t[i] != ')') return t;
		const std::string rest = bytes::clean(t.substr(i + 1));
		if (!rest.empty() && rest[0] != '(') return rest;
	}
	else if (i != t.size()) return t;
	return n < kGenreCount ? kGenres[n] : t;
}

// ---------------------------------------------------------------- ID3

/// The text of a frame. Several values: ", " between them.
std::string id3Text(const uint8_t* p, size_t n, int coding) {
	std::vector<std::string> all;
	if (coding == 1 || coding == 2) {
		bool big = coding == 2;
		size_t i = 0;
		while (i + 1 < n) {
			if (p[i] == 0xFF && p[i + 1] == 0xFE) big = false, i += 2;
			else if (p[i] == 0xFE && p[i + 1] == 0xFF) big = true, i += 2;
			size_t e = i;
			while (e + 1 < n && (p[e] || p[e + 1])) e += 2;
			all.push_back(bytes::fromUtf16(p + i, e - i, big));
			i = e + 2;
		}
	}
	else
		for (size_t i = 0; i < n;) {
			size_t e = i;
			while (e < n && p[e]) e++;
			const std::string s(reinterpret_cast<const char*>(p + i), e - i);
			all.push_back(coding == 3 && bytes::isUtf8(s) ? s : bytes::fromLatin(p + i, e - i));
			i = e + 1;
		}
	std::string out;
	for (const std::string& a : all) {
		const std::string c = bytes::clean(a);
		if (!c.empty()) out += (out.empty() ? "" : ", ") + c;
	}
	return out;
}
/// Where the text that starts at `i` ends, its zeros passed.
size_t id3After(const std::vector<uint8_t>& d, size_t i, int coding) {
	if (coding == 1 || coding == 2) {
		while (i + 1 < d.size() && (d[i] || d[i + 1])) i += 2;
		return std::min(d.size(), i + 2);
	}
	while (i < d.size() && d[i]) i++;
	return std::min(d.size(), i + 1);
}
void unsync(std::vector<uint8_t>& d) {
	size_t o = 0;
	for (size_t i = 0; i < d.size(); i++) {
		d[o++] = d[i];
		if (d[i] == 0xFF && i + 1 < d.size() && d[i + 1] == 0) i++;
	}
	d.resize(o);
}

void id3Frame(const std::string& id, const std::vector<uint8_t>& d, Bag& b) {
	if (d.size() < 2) return;
	auto text = [&] { return id3Text(d.data() + 1, d.size() - 1, d[0]); };
	if (id == "TIT2" || id == "TT2") take(b.title, text());
	else if (id == "TPE1" || id == "TP1") take(b.artist, text());
	else if (id == "TALB" || id == "TAL") take(b.album, text());
	else if (id == "TCON" || id == "TCO") take(b.genre, genreOf(text()));
	else if (id == "TPUB" || id == "TPB") take(b.label, text());
	else if (id == "TYER" || id == "TYE" || id == "TDRC" || id == "TDRL" || id == "TORY" || id == "TDOR") takeYear(b, text());
	else if (id == "TBPM" || id == "TBP") takeBpm(b, text());
	else if (id == "TKEY" || id == "TKE") takeKey(b, text());
	else if (id == "TXXX" || id == "TXX") {
		const size_t v = id3After(d, 1, d[0]);
		const std::string name = bytes::fold(id3Text(d.data() + 1, v - 1, d[0])), value = id3Text(d.data() + v, d.size() - v, d[0]);
		if (name == "initialkey" || name == "initial key" || name == "key") takeKey(b, value);
		else if (name == "bpm" || name == "fbpm") takeBpm(b, value);
		else if (name == "label" || name == "publisher") take(b.label, value);
		else if (name == "comment") take(b.comment, value);
	}
	else if ((id == "COMM" || id == "COM") && d.size() > 5) {
		const size_t v = id3After(d, 4, d[0]);
		const std::string name = id3Text(d.data() + 4, v - 4, d[0]), value = id3Text(d.data() + v, d.size() - v, d[0]);
		if (name.compare(0, 4, "iTun") != 0 && name.compare(0, 4, "Song") != 0) take(b.comment, value);
	}
	else if (id == "POPM" || id == "POP") {
		const size_t v = id3After(d, 0, 0);
		if (v < d.size() && b.rating < 0) b.rating = d[v] == 0 ? 0 : d[v] < 32 ? 1 : d[v] < 96 ? 2 : d[v] < 160 ? 3 : d[v] < 224 ? 4 : 5;
	}
	else if (id == "APIC" || id == "PIC") {
		size_t i = id == "PIC" ? 4 : id3After(d, 1, 0);
		if (i + 1 >= d.size()) return;
		const int kind = d[i];
		i = id3After(d, i + 1, d[0]);
		if (i < d.size()) takeCover(b, d.data() + i, d.size() - i, kind == 3 ? 3 : kind == 0 ? 2 : 1);
	}
}

/// The tag at `at`: how long it is, 0 when there is none.
int64_t id3v2(In& in, int64_t at, Bag& b) {
	uint8_t h[10];
	if (in.at(at, h, 10) != 10 || std::memcmp(h, "ID3", 3) || h[3] < 2 || h[3] > 4 || ((h[6] | h[7] | h[8] | h[9]) & 0x80)) return 0;
	const int version = h[3], flags = h[5];
	const int64_t size = bytes::sync32(h + 6), whole = 10 + size + (version == 4 && (flags & 16) ? 10 : 0);
	int64_t pos = at + 10;
	const int64_t end = std::min(in.size, at + 10 + size);
	std::vector<uint8_t> flat;  // versions 2 and 3: the tag is unwoven as a whole
	const bool woven = (flags & 128) && version < 4;
	if (woven) flat = in.part(pos, end - pos), unsync(flat);
	auto bytesAt = [&](int64_t p, void* to, size_t n) {
		if (!woven) return p + int64_t(n) <= end && in.at(p, to, n) == n;
		const int64_t i = p - (at + 10);
		return i >= 0 && i + int64_t(n) <= int64_t(flat.size()) && (std::memcpy(to, &flat[size_t(i)], n), true);
	};
	if ((flags & 64) && version >= 3 && bytesAt(pos, h, 4)) pos += version == 4 ? bytes::sync32(h) : 4 + int64_t(bytes::be32(h));
	const int head = version == 2 ? 6 : 10;
	for (int k = 0; k < 2000; k++) {
		if (pos + head > end || !bytesAt(pos, h, size_t(head)) || h[0] < 'A' || h[0] > 'Z') break;
		const std::string id(reinterpret_cast<const char*>(h), version == 2 ? 3 : 4);
		int64_t n = version == 2 ? bytes::be24(h + 3) : version == 3 ? bytes::be32(h + 4) : bytes::sync32(h + 4);
		if (version == 4 && ((h[4] | h[5] | h[6] | h[7]) & 0x80 || n > 127)) {  // iTunes wrote plain sizes: the next frame tells
			uint8_t t[4];
			const int64_t raw = bytes::be32(h + 4);
			auto frame = [&](int64_t p) { return p == end || (bytesAt(p, t, 4) && ((t[0] >= 'A' && t[0] <= 'Z' && t[1] >= '0' && t[1] <= 'Z') || !t[0])); };
			if (!frame(pos + 10 + n) && frame(pos + 10 + raw)) n = raw;
		}
		const int f2 = version == 2 ? 0 : h[9];
		pos += head;
		if (n <= 0 || pos + n > end) {
			if (n <= 0) continue;
			break;
		}
		const bool picture = id == "APIC" || id == "PIC";
		const bool packed = version == 3 ? (f2 & 0xC0) != 0 : version == 4 && (f2 & 0x0C) != 0;
		if ((!picture || b.cover) && !packed && (picture || n < (1 << 20)) && (id[0] == 'T' || id[0] == 'C' || id[0] == 'P' || picture)) {
			std::vector<uint8_t> d;
			if (woven) {
				const int64_t i = pos - (at + 10);
				if (i + n <= int64_t(flat.size())) d.assign(flat.begin() + std::ptrdiff_t(i), flat.begin() + std::ptrdiff_t(i + n));
			}
			else d = in.part(pos, n);
			if (version == 4 && ((f2 & 2) || (flags & 128))) unsync(d);
			if (version == 4 && (f2 & 1) && d.size() >= 4) d.erase(d.begin(), d.begin() + 4);
			id3Frame(id, d, b);
		}
		pos += n;
	}
	return whole;
}

void id3v1(In& in, Bag& b) {
	uint8_t t[128];
	if (in.size < 128 || in.at(in.size - 128, t, 128) != 128 || std::memcmp(t, "TAG", 3)) return;
	auto text = [&](int at, int n) {
		int e = 0;
		while (e < n && t[at + e]) e++;
		return bytes::fromLatin(t + at, size_t(e));
	};
	take(b.title, text(3, 30)), take(b.artist, text(33, 30)), take(b.album, text(63, 30)), takeYear(b, text(93, 4)), take(b.comment, text(97, t[125] ? 30 : 28));
	if (t[127] < kGenreCount) take(b.genre, kGenres[t[127]]);
}

/// One "NAME" and its value, as Vorbis comments and APE write them.
void named(const std::string& name, const std::string& value, Bag& b) {
	const std::string n = bytes::fold(name);
	if (n == "title") take(b.title, value);
	else if (n == "artist") b.artist.empty() ? take(b.artist, value) : void(b.artist += ", " + bytes::clean(value));
	else if (n == "album") take(b.album, value);
	else if (n == "genre") take(b.genre, genreOf(value));
	else if (n == "label" || n == "organization" || n == "publisher") take(b.label, value);
	else if (n == "date" || n == "year" || n == "originaldate") takeYear(b, value);
	else if (n == "comment" || n == "description") take(b.comment, value);
	else if (n == "bpm" || n == "tempo") takeBpm(b, value);
	else if (n == "initialkey" || n == "initial key" || n == "key") takeKey(b, value);
	else if (n == "rating" && b.rating < 0) {
		int v = 0;
		for (char c : value)
			if (c >= '0' && c <= '9' && v < 1000) v = 10 * v + (c - '0');
		b.rating = std::min(5, v <= 5 ? v : v <= 100 ? (v + 10) / 20 : (v + 25) / 51);
	}
}

void ape(In& in, Bag& b) {
	uint8_t f[32];
	int64_t end = in.size;
	for (int k = 0; k < 2; k++, end -= 128)  // before an ID3v1, or at the end
		if (end >= 32 && in.at(end - 32, f, 32) == 32 && !std::memcmp(f, "APETAGEX", 8)) {
			const int64_t size = bytes::le32(f + 12), count = bytes::le32(f + 16);
			if (size < 32 || size > end) return;
			const std::vector<uint8_t> d = in.part(end - size, size - 32, 1 << 24);
			size_t i = 0;
			for (int64_t c = 0; c < count && i + 9 < d.size(); c++) {
				const size_t n = bytes::le32(&d[i]);
				const uint32_t flags = bytes::le32(&d[i + 4]);
				size_t z = i + 8;
				while (z < d.size() && d[z]) z++;
				if (z + 1 > d.size() || n > d.size() - (z + 1)) return;
				if (((flags >> 1) & 3) == 0) named(std::string(d.begin() + std::ptrdiff_t(i + 8), d.begin() + std::ptrdiff_t(z)), std::string(d.begin() + std::ptrdiff_t(z + 1), d.begin() + std::ptrdiff_t(z + 1 + n)), b);
				i = z + 1 + n;
			}
			return;
		}
}

// ---------------------------------------------------------------- Vorbis comments, FLAC, OGG

void flacPicture(const uint8_t* p, size_t n, Bag& b) {
	if (n < 32) return;
	const uint32_t kind = bytes::be32(p);
	size_t i = 4;
	for (int k = 0; k < 2; k++) {
		const size_t s = bytes::be32(p + i);
		if (s > n || i + 4 + s + 4 > n) return;
		i += 4 + s;
	}
	if (i + 20 > n) return;
	const size_t s = bytes::be32(p + i + 16);
	if (s <= n - (i + 20)) takeCover(b, p + i + 20, s, kind == 3 ? 3 : 1);
}
std::vector<uint8_t> base64(const std::string& s) {
	std::vector<uint8_t> out;
	uint32_t v = 0;
	int bits = 0;
	for (char c : s) {
		const int k = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
		if (k < 0) continue;
		v = (v << 6) | uint32_t(k), bits += 6;
		if (bits >= 8) bits -= 8, out.push_back(uint8_t(v >> bits));
	}
	return out;
}
void vorbisComments(const uint8_t* p, size_t n, Bag& b) {
	if (n < 8) return;
	size_t i = 4 + size_t(bytes::le32(p));
	if (i + 4 > n || i < 4) return;
	const uint32_t count = bytes::le32(p + i);
	i += 4;
	for (uint32_t k = 0; k < count && i + 4 <= n; k++) {
		const size_t s = bytes::le32(p + i);
		i += 4;
		if (s > n - i) return;
		const std::string c(reinterpret_cast<const char*>(p + i), s);
		i += s;
		const size_t e = c.find('=');
		if (e == std::string::npos) continue;
		const std::string name = bytes::fold(c.substr(0, e));
		if (name == "metadata_block_picture" || name == "coverart") {
			if (!b.cover) continue;
			const std::vector<uint8_t> d = base64(c.substr(e + 1));
			if (name == "coverart") takeCover(b, d.data(), d.size(), 1);
			else flacPicture(d.data(), d.size(), b);
		}
		else named(name, c.substr(e + 1), b);
	}
}

void flac(In& in, int64_t at, Facts& f, Bag& b) {
	uint8_t h[34];
	int64_t pos = at + 4;
	for (int k = 0; k < 200 && in.at(pos, h, 4) == 4; k++) {
		const int kind = h[0] & 127;
		const bool last = (h[0] & 128) != 0;
		const int64_t n = bytes::be24(h + 1);
		pos += 4;
		if (kind == 0 && in.at(pos, h, 34) == 34) {
			f.fileRate = int((uint32_t(h[10]) << 12) | (uint32_t(h[11]) << 4) | (h[12] >> 4));
			const uint64_t total = (uint64_t(h[13] & 15) << 32) | bytes::be32(h + 14);
			if (f.fileRate > 0) f.seconds = float(double(total) / f.fileRate);
		}
		else if (kind == 4) {
			const std::vector<uint8_t> d = in.part(pos, n);
			vorbisComments(d.data(), d.size(), b);
		}
		else if (kind == 6 && b.cover) {
			const std::vector<uint8_t> d = in.part(pos, n);
			flacPicture(d.data(), d.size(), b);
		}
		pos += n;
		if (last) break;
	}
}

void ogg(In& in, Facts& f, Bag& b) {
	// the first packets, put together from their pages
	std::vector<uint8_t> packet;
	int which = 0;
	int64_t pos = 0;
	uint8_t h[27 + 255];
	bool flacIn = false;
	for (int page = 0; page < 4000 && which < 3; page++) {
		if (in.at(pos, h, 27) != 27 || !bytes::is(h, "OggS") || in.at(pos + 27, h + 27, h[26]) != h[26]) break;
		int64_t at = pos + 27 + h[26];
		for (int s = 0; s < h[26] && which < 3; s++) {
			const std::vector<uint8_t> d = in.part(at, h[27 + s]);
			packet.insert(packet.end(), d.begin(), d.end()), at += h[27 + s];
			if (h[27 + s] == 255) continue;
			if (which == 0) {
				if (packet.size() >= 30 && !std::memcmp(packet.data(), "\x01vorbis", 7)) f.fileRate = int(bytes::le32(&packet[12]));
				else if (packet.size() >= 51 && !std::memcmp(packet.data(), "\x7f" "FLAC", 5)) {
					const uint8_t* i = &packet[17];
					flacIn = true, f.fileRate = int((uint32_t(i[10]) << 12) | (uint32_t(i[11]) << 4) | (i[12] >> 4));
				}
				else if (packet.size() >= 19 && !std::memcmp(packet.data(), "OpusHead", 8)) f.fileRate = 48000;
				else return;
			}
			else if (packet.size() > 8 && !std::memcmp(packet.data(), "\x03vorbis", 7)) { vorbisComments(&packet[7], packet.size() - 7, b); which = 3; }
			else if (packet.size() > 8 && !std::memcmp(packet.data(), "OpusTags", 8)) { vorbisComments(&packet[8], packet.size() - 8, b); which = 3; }
			else if (flacIn && packet.size() > 4 && (packet[0] & 127) == 4) { vorbisComments(&packet[4], packet.size() - 4, b); which = 3; }
			which++, packet.clear();
		}
		pos += 27 + h[26];
		for (int s = 0; s < h[26]; s++) pos += h[27 + s];
	}
	// its length: the place written in its last page
	const std::vector<uint8_t> d = in.part(std::max<int64_t>(0, in.size - 70000), 70000);
	for (size_t i = d.size() >= 27 ? d.size() - 27 : 0; i > 0; i--)
		if (bytes::is(&d[i], "OggS") && bytes::le64(&d[i + 6]) != ~uint64_t(0)) {
			if (f.fileRate > 0) f.seconds = float(double(bytes::le64(&d[i + 6])) / f.fileRate);
			break;
		}
}

// ---------------------------------------------------------------- MP4

struct Atom { int64_t from, end; uint32_t name; };
constexpr uint32_t four(const char* n) { return (uint32_t(uint8_t(n[0])) << 24) | (uint32_t(uint8_t(n[1])) << 16) | (uint32_t(uint8_t(n[2])) << 8) | uint8_t(n[3]); }
/// The atom at `at`, `at` moved after it. False: no more.
bool atom(In& in, int64_t& at, int64_t end, Atom& a) {
	uint8_t h[16];
	if (at + 8 > end || in.at(at, h, 8) != 8) return false;
	int64_t n = bytes::be32(h), head = 8;
	a.name = bytes::be32(h + 4);
	if (n == 1) {
		if (in.at(at, h, 16) != 16) return false;
		n = int64_t(bytes::be64(h + 8)), head = 16;
	}
	else if (n == 0) n = end - at;
	if (n < head || n > end - at) return false;
	a.from = at + head, a.end = at + n, at += n;
	return true;
}
void mp4Item(In& in, const Atom& item, Bag& b) {
	Atom a;
	int64_t at = item.from;
	std::string name;
	while (atom(in, at, item.end, a)) {
		if (a.name == four("name")) {
			const std::vector<uint8_t> d = in.part(a.from + 4, a.end - a.from - 4, 256);
			name = bytes::fold(std::string(d.begin(), d.end()));
		}
		if (a.name != four("data") || a.end - a.from < 8) continue;
		if (item.name == four("covr") && !b.cover) return;
		const std::vector<uint8_t> d = in.part(a.from + 8, a.end - a.from - 8);
		const std::string s(d.begin(), d.end());
		const size_t n = d.size();
		switch (item.name) {
			case four("\xa9nam"): take(b.title, s); break;
			case four("\xa9" "ART"): take(b.artist, s); break;
			case four("\xa9" "alb"): take(b.album, s); break;
			case four("\xa9gen"): take(b.genre, genreOf(s)); break;
			case four("\xa9" "day"): takeYear(b, s); break;
			case four("\xa9" "cmt"): take(b.comment, s); break;
			case four("\xa9" "pub"): take(b.label, s); break;
			case four("gnre"): if (n >= 2 && bytes::be16(d.data()) >= 1 && bytes::be16(d.data()) <= kGenreCount) take(b.genre, kGenres[bytes::be16(d.data()) - 1]); break;
			case four("tmpo"): if (n >= 2 && b.bpm <= 0.0 && bytes::be16(d.data()) >= 30 && bytes::be16(d.data()) <= 400) b.bpm = bytes::be16(d.data()); break;
			case four("covr"): takeCover(b, d.data(), n, 2); break;
			case four("rate"): named("rating", s, b); break;
			case four("----"): if (n < 4096) named(name, s, b); break;
			default: break;
		}
	}
}
void mp4(In& in, int64_t from, int64_t end, int depth, Facts& f, Bag& b) {
	Atom a;
	uint8_t h[64];
	for (int k = 0; k < 4000 && atom(in, from, end, a); k++) {
		const size_t n = size_t(std::min<int64_t>(int64_t(sizeof(h)), a.end - a.from));
		switch (a.name) {
			case four("moov"): case four("trak"): case four("mdia"): case four("minf"): case four("stbl"): case four("udta"):
				if (depth < 8) mp4(in, a.from, a.end, depth + 1, f, b);
				break;
			case four("meta"): if (depth < 8) mp4(in, a.from + 4, a.end, depth + 1, f, b); break;
			case four("ilst"):
				for (Atom i; atom(in, a.from, a.end, i);) mp4Item(in, i, b);
				break;
			case four("mvhd"):
				if (in.at(a.from, h, n) == n && n >= 32) {
					const double unit = bytes::be32(h + (h[0] ? 20 : 12)), length = h[0] ? double(bytes::be64(h + 24)) : double(bytes::be32(h + 16));
					if (unit > 0.0 && length / unit < 1e6) f.seconds = float(length / unit);
				}
				break;
			case four("stsd"):
				if (in.at(a.from, h, n) == n && n >= 44 && (bytes::is(h + 12, "mp4a") || bytes::is(h + 12, "alac"))) f.fileRate = int(bytes::be16(h + 40));
				break;
			default: break;
		}
	}
}

/// The sound track among the tracks: its clock, its edit list. `clock`: of the whole.
void trims(In& in, int64_t from, int64_t end, int depth, double clock, double& skip, double& length) {
	Atom a;
	uint8_t h[40];
	double mine = 0.0, start = 0.0, lasts = 0.0;
	bool sound = false;
	for (int k = 0; k < 4000 && atom(in, from, end, a); k++) {
		const size_t n = size_t(std::min<int64_t>(int64_t(sizeof(h)), a.end - a.from));
		if (a.name == four("moov") || a.name == four("trak") || a.name == four("udta") || a.name == four("meta") || a.name == four("ilst")) {
			if (depth < 8) trims(in, a.from + (a.name == four("meta") ? 4 : 0), a.end, depth + 1, clock, skip, length);
		}
		else if (a.name == four("mvhd") && n >= 32 && in.at(a.from, h, n) == n) clock = bytes::be32(h + (h[0] ? 20 : 12));
		else if (a.name == four("edts")) {
			Atom e;
			int64_t at = a.from;
			if (!atom(in, at, a.end, e) || e.name != four("elst")) continue;
			const std::vector<uint8_t> d = in.part(e.from, e.end - e.from, 4096);
			const size_t each = !d.empty() && d[0] ? 20 : 12;
			for (size_t i = 8; i + each <= d.size(); i += each) {
				const int64_t media = each == 20 ? int64_t(bytes::be64(&d[i + 8])) : int32_t(bytes::be32(&d[i + 4]));
				if (media < 0) continue;  // an empty one
				start = double(media), lasts = each == 20 ? double(bytes::be64(&d[i])) : double(bytes::be32(&d[i]));
				break;
			}
		}
		else if (a.name == four("mdia")) {
			Atom m;
			for (int64_t at = a.from; atom(in, at, a.end, m);) {
				const size_t s = size_t(std::min<int64_t>(int64_t(sizeof(h)), m.end - m.from));
				if (s < 24 || in.at(m.from, h, s) != s) continue;
				if (m.name == four("mdhd")) mine = bytes::be32(h + (h[0] ? 20 : 12));
				else if (m.name == four("hdlr")) sound = bytes::is(h + 8, "soun");
			}
		}
		else if (a.name == four("----")) {
			const std::vector<uint8_t> d = in.part(a.from, a.end - a.from, 1024);
			const std::string s(d.begin(), d.end());
			const size_t name = s.find("iTunSMPB"), data = s.find("data", name == std::string::npos ? 0 : name);
			if (name == std::string::npos || data == std::string::npos || skip > 0.0) continue;
			// " 00000000 00000840 000001CA 00000000003F31F6 ...": before, after, the sound
			unsigned long long v[4] = {};
			const std::string t = s.substr(std::min(s.size(), data + 12));
			size_t i = 0;
			for (unsigned long long& x : v) {
				while (i < t.size() && t[i] == ' ') i++;
				for (; i < t.size() && std::isxdigit(static_cast<unsigned char>(t[i])); i++) x = x * 16 + static_cast<unsigned long long>(t[i] <= '9' ? t[i] - '0' : (t[i] | 32) - 'a' + 10);
			}
			if (v[1] < 20000) skip = -double(v[1]), length = -double(v[3]);  // in frames: under 0 says so
		}
	}
	if (sound && mine > 0.0 && start > 0.0 && start / mine < 1.0) skip = start / mine, length = clock > 0.0 ? lasts / clock : 0.0;
}

// ---------------------------------------------------------------- WAV, AIFF

void chunks(In& in, bool aiff, Facts& f, Bag& b) {
	uint8_t h[40];
	int64_t at = 12, wide = 0, sound = 0;
	double step = 0.0;
	while (at + 8 <= in.size && in.at(at, h, 8) == 8) {
		const uint32_t id = bytes::be32(h);
		int64_t n = aiff ? bytes::be32(h + 4) : bytes::le32(h + 4);
		at += 8;
		if (id == four("data") && n == int64_t(0xFFFFFFFF) && wide > 0) n = wide;
		if (id == four("data") && n == 0) n = in.size - at;
		n = std::min(n, in.size - at);
		if (id == four("ds64") && in.at(at, h, 16) == 16) wide = int64_t(bytes::le64(h + 8));
		else if (id == four("fmt ") && in.at(at, h, 16) == 16) f.fileRate = int(bytes::le32(h + 4)), step = bytes::le16(h + 12) ? bytes::le16(h + 12) : bytes::le32(h + 8) / std::max(1.0, double(f.fileRate));
		else if (id == four("data") || id == four("SSND")) sound = std::max(sound, n);
		else if (id == four("COMM") && in.at(at, h, 18) == 18) {
			const double rate = bytes::extended(h + 8);
			f.fileRate = rate > 0.0 && rate < 1e6 ? int(std::lround(rate)) : 0, step = int16_t(bytes::be16(h)) * ((int16_t(bytes::be16(h + 6)) + 7) / 8);
		}
		else if (id == four("id3 ") || id == four("ID3 ")) id3v2(in, at, b);
		else if (id == four("acid") && n >= 24 && in.at(at, h, 24) == 24) {
			float t;
			const uint32_t v = bytes::le32(h + 20);
			std::memcpy(&t, &v, 4);
			if (b.bpm <= 0.0 && t >= 30.f && t <= 400.f) b.bpm = double(t);
		}
		else if (aiff && (id == four("NAME") || id == four("AUTH") || id == four("ANNO"))) {
			const std::vector<uint8_t> d = in.part(at, n, 4096);
			take(id == four("NAME") ? b.title : id == four("AUTH") ? b.artist : b.comment, bytes::fromLatin(d.data(), d.size()));
		}
		else if (id == four("LIST") && n >= 4 && in.at(at, h, 4) == 4 && bytes::is(h, "INFO")) {
			const std::vector<uint8_t> d = in.part(at + 4, n - 4, 1 << 20);
			for (size_t i = 0; i + 8 <= d.size();) {
				const uint32_t what = bytes::be32(&d[i]);
				const size_t s = std::min<size_t>(bytes::le32(&d[i + 4]), d.size() - i - 8);
				size_t z = 0;
				while (z < s && d[i + 8 + z]) z++;
				const std::string v = bytes::fromLatin(d.data() + i + 8, z);
				if (what == four("INAM")) take(b.title, v);
				else if (what == four("IART")) take(b.artist, v);
				else if (what == four("IPRD")) take(b.album, v);
				else if (what == four("IGNR")) take(b.genre, genreOf(v));
				else if (what == four("ICMT")) take(b.comment, v);
				else if (what == four("ICRD")) takeYear(b, v);
				else if (what == four("IKEY")) takeKey(b, v);
				else if (what == four("IBPM")) takeBpm(b, v);
				i += 8 + s + (s & 1);
			}
		}
		at += n + (n & 1);
	}
	if (step > 0.0 && f.fileRate > 0) f.seconds = float(double(sound) / step / f.fileRate);
}

// ---------------------------------------------------------------- the frames of an MP3, of an AAC

struct Frame { int size = 0, rate = 0, kbps = 0, samples = 0, side = 0; };
bool mp3Frame(const uint8_t* h, Frame& f) {
	if (h[0] != 0xFF || (h[1] & 0xE0) != 0xE0) return false;
	const int version = (h[1] >> 3) & 3, layer = (h[1] >> 1) & 3, rate = (h[2] >> 2) & 3, bits = h[2] >> 4;
	if (version == 1 || layer != 1 || rate == 3 || bits == 0 || bits == 15) return false;
	static const int k1[15] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320}, k2[15] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
	static const int hz[3] = {44100, 48000, 32000};
	const bool one = version == 3, mono = (h[3] >> 6) == 3;
	f.rate = hz[rate] >> (one ? 0 : version == 2 ? 1 : 2), f.kbps = one ? k1[bits] : k2[bits], f.samples = one ? 1152 : 576;
	f.size = f.samples / 8 * f.kbps * 1000 / f.rate + ((h[2] >> 1) & 1), f.side = one ? (mono ? 17 : 32) : (mono ? 9 : 17);
	return f.size > 24;
}
void mp3Length(In& in, int64_t at, Facts& f) {
	const std::vector<uint8_t> d = in.part(at, 1 << 17);
	for (size_t i = 0; i + 4 < d.size(); i++) {
		Frame a, c;
		if (!mp3Frame(&d[i], a)) continue;
		if (i + size_t(a.size) + 4 <= d.size() && (!mp3Frame(&d[i + size_t(a.size)], c) || c.rate != a.rate)) continue;  // it was not one
		f.fileRate = a.rate;
		const double sound = double(in.size - at) - double(i);
		const size_t x = i + 4 + size_t(a.side);
		double frames = 0.0, cut = 0.0;
		if (x + 160 < d.size() && (bytes::is(&d[x], "Xing") || bytes::is(&d[x], "Info")) && (d[x + 7] & 1)) {
			frames = bytes::be32(&d[x + 8]);
			const int flags = d[x + 7];
			const size_t l = x + 8 + 4 + (flags & 2 ? 4 : 0) + (flags & 4 ? 100 : 0) + (flags & 8 ? 4 : 0);
			if (l + 24 < d.size() && d[l]) cut = ((d[l + 21] << 4) | (d[l + 22] >> 4)) + (((d[l + 22] & 15) << 8) | d[l + 23]);
		}
		else if (i + 36 + 18 < d.size() && bytes::is(&d[i + 36], "VBRI")) frames = bytes::be32(&d[i + 36 + 14]);
		if (frames > 0.0 && frames < 1e8) f.seconds = float(std::max(0.0, frames * a.samples - cut) / a.rate);
		else f.seconds = float(sound * 8.0 / (a.kbps * 1000.0)), f.bitrate = a.kbps;
		return;
	}
}
void adtsLength(In& in, int64_t at, Facts& f) {  // the mean of its first frames
	static const int hz[16] = {96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350, 0, 0, 0};
	const std::vector<uint8_t> d = in.part(at, 1 << 17);
	size_t i = 0;
	int n = 0;
	while (i + 7 < d.size() && d[i] == 0xFF && (d[i + 1] & 0xF6) == 0xF0) {
		const size_t s = (size_t(d[i + 3] & 3) << 11) | (size_t(d[i + 4]) << 3) | (d[i + 5] >> 5);
		if (s < 7) break;
		f.fileRate = hz[(d[i + 2] >> 2) & 15], i += s, n++;
	}
	if (n && i && f.fileRate) f.seconds = float(double(in.size - at) / (double(i) / n) * 1024.0 / f.fileRate);
}

// ---------------------------------------------------------------- the whole

void gather(In& in, const std::string& path, Kind k, Facts& f, Bag& b) {
	int64_t at = 0;
	for (int t = 0; t < 4; t++) {
		const int64_t n = id3v2(in, at, b);
		if (!n) break;
		at += n;
	}
	switch (k) {
		case Kind::WAV: chunks(in, false, f, b); break;
		case Kind::AIFF: chunks(in, true, f, b); break;
		case Kind::FLAC: flac(in, at, f, b); break;
		case Kind::OGG_VORBIS: case Kind::OGG_FLAC: case Kind::OGG_OPUS: ogg(in, f, b); break;
		case Kind::MP4: mp4(in, 0, in.size, 0, f, b); break;
		case Kind::AAC: adtsLength(in, at, f), id3v1(in, b); break;
		case Kind::MP3: mp3Length(in, at, f), ape(in, b), id3v1(in, b); break;
		default: break;
	}
	(void)path;
}

/// "03 - Artist - Title", "Artist_-_Title", "A1. Title".
void byItsName(const std::string& path, std::string& artist, std::string& title) {
	std::string s = bytes::stem(path);
	if (s.find(' ') == std::string::npos) std::replace(s.begin(), s.end(), '_', ' ');
	s = bytes::clean(s);
	auto number = [](const std::string& t) {  // of a track: how many letters it takes, 0 none
		size_t i = 0;
		if (t.size() > 2 && ((t[0] >= 'A' && t[0] <= 'H') || (t[0] >= 'a' && t[0] <= 'h')) && t[1] >= '1' && t[1] <= '9') i = 1;
		const size_t from = i;
		while (i < t.size() && i < from + 3 && t[i] >= '0' && t[i] <= '9') i++;
		if (i == from) return size_t(0);
		size_t z = i;
		while (z < t.size() && (t[z] == ' ' || t[z] == '.' || t[z] == '-' || t[z] == ')')) z++;
		// "808 State" keeps its number: two figures at least with a zero first, or a sign after them
		const bool sign = z > i && t.find_first_not_of(' ', i) < z;
		return z < t.size() && z > i && (sign || t[from] == '0') ? z : size_t(0);
	};
	const size_t n = number(s);
	const std::string t = s.substr(n);
	size_t cut = t.find(" - "), wide = 3;
	if (cut == std::string::npos) cut = t.find(" \xE2\x80\x93 "), wide = 5;
	if (cut != std::string::npos && cut > 0) {
		std::string a = bytes::clean(t.substr(0, cut)), r = bytes::clean(t.substr(cut + wide));
		const size_t again = number(r);  // "Artist - 03 - Title"
		if (again) r = r.substr(again);
		if (!a.empty() && !r.empty()) { artist = a, title = r; return; }
	}
	title = t.empty() ? s : t;
}

}  // namespace

void mp4Trim(In& in, double& skip, double& length) {
	skip = length = 0.0;
	trims(in, 0, in.size, 0, 0.0, skip, length);
}

bool readTags(const std::string& path, Facts& out, std::string& why) {
	out.path = path;
	try {
		In in(path);
		if (!in) return why = "not found", false;
		out.size = in.size;
#ifdef _WIN32
		struct _stat64 st;
		if (!_wstat64(std::filesystem::u8path(path).c_str(), &st)) out.modified = int64_t(st.st_mtime);
#else
		struct stat st;
		if (!stat(path.c_str(), &st)) out.modified = int64_t(st.st_mtime);
#endif
		const Kind k = in.size > 0 ? kindOf(in, path) : Kind::NONE;
		Bag b;
		gather(in, path, k, out, b);
		out.title = b.title, out.artist = b.artist, out.album = b.album, out.genre = b.genre, out.label = b.label, out.comment = b.comment;
		if (out.comment.size() > 400) {
			size_t n = 400;
			while (n > 0 && (uint8_t(out.comment[n]) & 0xC0) == 0x80) n--;  // a letter is not cut in two
			out.comment = bytes::clean(out.comment.substr(0, n));
		}
		out.year = b.year;
		if (b.rating >= 0) out.rating = b.rating;
		if (b.key >= 0) out.key = b.key;
		if (b.bpm > 0.0 && !out.grid.byHand) out.grid.bpm = b.bpm, out.grid.confidence = 0.f;  // a hint: no beat is known yet
		if (out.title.empty()) {
			std::string a;
			byItsName(path, a, out.title);
			if (out.artist.empty()) out.artist = a;
		}
		if (!(out.seconds > 0.f) || !std::isfinite(out.seconds)) out.seconds = 0.f;
		if (!out.bitrate && out.seconds > 0.f) out.bitrate = int(std::lround(std::min(1e6, double(in.size) * 8.0 / out.seconds / 1000.0)));
		if (in.size <= 0) return why = "empty", false;
		if (k == Kind::NONE) return why = "not a music file", false;
		if (k == Kind::OGG_OPUS) return why = "Opus is not readable", false;
	}
	catch (std::exception&) { return why = "damaged", false; }
	why.clear();
	return true;
}

std::vector<uint8_t> readCover(const std::string& path) {
	std::vector<uint8_t> cover;
	try {
		In in(path);
		if (!in || in.size <= 0) return cover;
		Bag b;
		b.cover = &cover;
		Facts f;
		gather(in, path, kindOf(in, path), f, b);
	}
	catch (std::exception&) { cover.clear(); }
	return cover;
}

}  // namespace confluence
