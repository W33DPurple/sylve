#pragma once
// What the files of CONFLUENCE's library share: opening them by a UTF-8 path, their bytes in
// either order, their text in any encoding, and the letters a search compares. Pure C++17.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>
#include <sys/stat.h>

namespace confluence {
namespace bytes {

// --- the disk
#ifdef _WIN32
inline FILE* openRead(const std::string& path) {
	try { return _wfopen(std::filesystem::u8path(path).c_str(), L"rb"); }
	catch (...) { return nullptr; }  // not UTF-8
}
inline FILE* openWrite(const std::string& path) {
	try { return _wfopen(std::filesystem::u8path(path).c_str(), L"wb"); }
	catch (...) { return nullptr; }
}
inline int seek(FILE* f, int64_t at, int how) { return _fseeki64(f, at, how); }
inline int64_t tell(FILE* f) { return _ftelli64(f); }
#else
inline FILE* openRead(const std::string& path) { return std::fopen(path.c_str(), "rb"); }
inline FILE* openWrite(const std::string& path) { return std::fopen(path.c_str(), "wb"); }
inline int seek(FILE* f, int64_t at, int how) { return fseeko(f, off_t(at), how); }
inline int64_t tell(FILE* f) { return int64_t(ftello(f)); }
#endif

/// Its size and when it was last written, as they are on the disk now. False: it is not there.
inline bool stamp(const std::string& path, int64_t& size, int64_t& modified) {
#ifdef _WIN32
	struct _stat64 st;
	try {
		if (_wstat64(std::filesystem::u8path(path).c_str(), &st)) return false;
	}
	catch (...) { return false; }
#else
	struct stat st;
	if (stat(path.c_str(), &st)) return false;
#endif
	size = int64_t(st.st_size), modified = int64_t(st.st_mtime);
	return true;
}

/// A file read here and there. Never past its end: what is missing is said by the count.
struct In {
	FILE* f = nullptr;
	int64_t size = 0;
	explicit In(const std::string& path) : f(openRead(path)) {
		if (f && !seek(f, 0, SEEK_END)) size = tell(f);
		if (f) seek(f, 0, SEEK_SET);
	}
	~In() { if (f) std::fclose(f); }
	In(const In&) = delete;
	In& operator=(const In&) = delete;
	explicit operator bool() const { return f != nullptr; }
	size_t at(int64_t pos, void* to, size_t n) {
		if (!f || pos < 0 || pos >= size || seek(f, pos, SEEK_SET)) return 0;
		return std::fread(to, 1, n, f);
	}
	/// At most `most` bytes: a size written in a damaged file is not believed.
	std::vector<uint8_t> part(int64_t pos, int64_t n, int64_t most = int64_t(64) << 20) {
		std::vector<uint8_t> v;
		if (pos < 0 || pos >= size || n <= 0) return v;
		v.resize(size_t(std::min(std::min(n, size - pos), most)));
		v.resize(at(pos, v.data(), v.size()));
		return v;
	}
};

inline uint16_t be16(const uint8_t* p) { return uint16_t((p[0] << 8) | p[1]); }
inline uint32_t be24(const uint8_t* p) { return (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2]; }
inline uint32_t be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | be24(p + 1); }
inline uint64_t be64(const uint8_t* p) { return (uint64_t(be32(p)) << 32) | be32(p + 4); }
inline uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }
inline uint32_t le32(const uint8_t* p) { return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24); }
inline uint64_t le64(const uint8_t* p) { return uint64_t(le32(p)) | (uint64_t(le32(p + 4)) << 32); }
inline uint32_t sync32(const uint8_t* p) { return (uint32_t(p[0] & 127) << 21) | (uint32_t(p[1] & 127) << 14) | (uint32_t(p[2] & 127) << 7) | (p[3] & 127); }
inline bool is(const uint8_t* p, const char* four) { return !std::memcmp(p, four, 4); }
/// The 80 bits of an AIFF's rate.
inline double extended(const uint8_t* p) {
	const int e = ((p[0] & 0x7F) << 8) | p[1];
	return e ? std::ldexp(double(be64(p + 2)), e - 16383 - 63) : 0.0;
}

// --- names
inline std::string fileName(const std::string& path) {
	const size_t s = path.find_last_of("/\\");
	return s == std::string::npos ? path : path.substr(s + 1);
}
inline std::string folderOf(const std::string& path) {
	const size_t s = path.find_last_of("/\\");
	return s == std::string::npos ? std::string() : path.substr(0, s);
}
inline std::string stem(const std::string& path) {
	const std::string n = fileName(path);
	const size_t d = n.find_last_of('.');
	return d == std::string::npos || d == 0 ? n : n.substr(0, d);
}
/// "mp3", small letters, without its dot.
inline std::string extension(const std::string& path) {
	const std::string n = fileName(path);
	const size_t d = n.find_last_of('.');
	std::string e = d == std::string::npos ? std::string() : n.substr(d + 1);
	for (char& c : e)
		if (c >= 'A' && c <= 'Z') c = char(c + 32);
	return e;
}

// --- text
inline void put(std::string& s, uint32_t c) {
	if (c < 0x80) s += char(c);
	else if (c < 0x800) s += char(0xC0 | (c >> 6)), s += char(0x80 | (c & 63));
	else if (c < 0x10000) s += char(0xE0 | (c >> 12)), s += char(0x80 | ((c >> 6) & 63)), s += char(0x80 | (c & 63));
	else if (c < 0x110000) s += char(0xF0 | (c >> 18)), s += char(0x80 | ((c >> 12) & 63)), s += char(0x80 | ((c >> 6) & 63)), s += char(0x80 | (c & 63));
}
/// The next letter of a UTF-8 text; a byte that is none stands for itself, `bad` says it.
inline uint32_t next(const std::string& s, size_t& i, bool* bad = nullptr) {
	const uint8_t a = uint8_t(s[i++]);
	if (a < 0x80) return a;
	const int more = a >= 0xF0 && a < 0xF5 ? 3 : a >= 0xE0 && a < 0xF0 ? 2 : a >= 0xC2 && a < 0xE0 ? 1 : 0;
	uint32_t c = more == 3 ? a & 7 : more == 2 ? a & 15 : a & 31;
	bool ok = more > 0 && i + size_t(more) <= s.size();
	for (int k = 0; ok && k < more; k++) ok = (uint8_t(s[i + size_t(k)]) & 0xC0) == 0x80, c = (c << 6) | (uint8_t(s[i + size_t(k)]) & 63);
	ok = ok && !(more == 2 && c < 0x800) && !(more == 3 && (c < 0x10000 || c > 0x10FFFF)) && !(c >= 0xD800 && c < 0xE000);
	if (!ok) {
		if (bad) *bad = true;
		return a;
	}
	i += size_t(more);
	return c;
}
inline bool isUtf8(const std::string& s) {
	bool bad = false;
	for (size_t i = 0; i < s.size() && !bad;) next(s, i, &bad);
	return !bad;
}
/// One byte a letter, as Windows writes it in the west (ISO 8859-1 and its quotes and dashes).
inline std::string fromLatin(const uint8_t* p, size_t n) {
	static const uint16_t win[32] = {0x20AC, 0x81, 0x201A, 0x192, 0x201E, 0x2026, 0x2020, 0x2021, 0x2C6, 0x2030, 0x160, 0x2039, 0x152, 0x8D, 0x17D, 0x8F,
	                                 0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x2DC, 0x2122, 0x161, 0x203A, 0x153, 0x9D, 0x17E, 0x178};
	std::string s(reinterpret_cast<const char*>(p), n), out;
	bool high = false;
	for (char c : s) high |= (c & 0x80) != 0;
	if (!high || isUtf8(s)) return s;  // many programs write UTF-8 there all the same
	for (size_t i = 0; i < n; i++) put(out, p[i] >= 0x80 && p[i] < 0xA0 ? win[p[i] - 0x80] : p[i]);
	return out;
}
inline std::string fromUtf16(const uint8_t* p, size_t n, bool big) {
	std::string out;
	for (size_t i = 0; i + 1 < n; i += 2) {
		uint32_t c = big ? be16(p + i) : le16(p + i);
		if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) {
			const uint32_t d = big ? be16(p + i + 2) : le16(p + i + 2);
			if (d >= 0xDC00 && d < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00), i += 2;
		}
		if (c < 0xD800 || c >= 0xE000) put(out, c);
	}
	return out;
}
/// Without the blanks around it, nor the letters that cannot be shown.
inline std::string clean(const std::string& s) {
	std::string t;
	for (char c : s) t += uint8_t(c) < 32 ? ' ' : c;
	const size_t a = t.find_first_not_of(' ');
	return a == std::string::npos ? std::string() : t.substr(a, t.find_last_not_of(' ') - a + 1);
}

/// `c` as a search reads it: small, its accent gone. Appended to `out` (none, one or two letters).
inline void foldLetter(uint32_t c, std::string& out) {
	if (c < 0x80) { out += c >= 'A' && c <= 'Z' ? char(c + 32) : char(c); return; }
	// runs of a capital and its small letter: how many pairs
	auto runs = [&](uint32_t from, const char* r) {
		uint32_t at = from;
		for (; *r; r += 2) {
			at += 2u * uint32_t(r[1] - '0');
			if (c < at) { out += r[0]; return; }
		}
	};
	if (c >= 0xC0 && c <= 0xFF) {
		static const char* const t[32] = {"a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e", "i", "i", "i", "i",
		                                  "d", "n", "o", "o", "o", "o", "o", "x", "o", "u", "u", "u", "u", "y", "th", "ss"};
		out += c == 0xFF ? "y" : c == 0xF7 ? "/" : t[(c - 0xC0) & 31];
	}
	else if (c >= 0x100 && c < 0x132) runs(0x100, "a3c4d2e5g4h2i5");
	else if (c == 0x132 || c == 0x133) out += "ij";
	else if (c >= 0x134 && c < 0x138) runs(0x134, "j1k1");
	else if (c == 0x138) out += 'k';
	else if (c >= 0x139 && c < 0x149) runs(0x139, "l5n3");
	else if (c == 0x149) out += 'n';
	else if (c >= 0x14A && c < 0x152) runs(0x14A, "n1o3");
	else if (c == 0x152 || c == 0x153) out += "oe";
	else if (c >= 0x154 && c < 0x178) runs(0x154, "r3s4t3u6w1y1");
	else if (c == 0x178) out += 'y';
	else if (c >= 0x179 && c < 0x17F) runs(0x179, "z3");
	else if (c == 0x17F) out += 's';
	else if (c >= 0x1CD && c < 0x1DD) runs(0x1CD, "a1i1o1u5");
	else if (c >= 0x218 && c < 0x21C) runs(0x218, "s1t1");
	else if (c >= 0x300 && c < 0x370) {}  // an accent on its own
	else if (c >= 0x1E00 && c < 0x1E96) runs(0x1E00, "a1b3c1d5e5f1g1h5i2k3l4m3n4o4p2r4s5t4u5v2w5x2y1z3");
	else if (c >= 0x1EA0 && c < 0x1EFA) runs(0x1EA0, "a9a3e8i2o9o3u7y4");
	else if (c == 0x2018 || c == 0x2019 || c == 0x2B9 || c == 0x2BC) out += '\'';
	else if (c == 0x201C || c == 0x201D) out += '"';
	else if (c >= 0x2010 && c <= 0x2015) out += '-';
	else if (c == 0xA0 || c == 0x3000 || (c >= 0x2000 && c < 0x200B)) out += ' ';
	else if ((c >= 0x391 && c <= 0x3A9) || (c >= 0x410 && c <= 0x42F)) put(out, c + 32);  // Greek, Russian
	else if (c >= 0x400 && c <= 0x40F) put(out, c == 0x401 ? 0x435 : c + 80);
	else if (c == 0x451) put(out, 0x435);
	else if (c == 0x3C2) put(out, 0x3C3);
	else put(out, c);
}
inline std::string fold(const std::string& s) {
	std::string out;
	out.reserve(s.size());
	for (size_t i = 0; i < s.size();) foldLetter(next(s, i), out);
	return out;
}

/// "8A", "8a", "08A", "8m" / "8d" (Traktor), "Am", "A min", "A#m", "Bbmaj", "C sharp minor": 0-23, or -1.
int keyOf(const std::string& text);

}  // namespace bytes
}  // namespace confluence
