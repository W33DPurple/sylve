// CONFLUENCE, the weights of the stems: the download, its checksum, the archive opened.
#include "StemsGet.hpp"
#include "Bytes.hpp"
#include "StemsNet.hpp"
#include <chrono>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#else
#include <dlfcn.h>
#endif

extern "C" int stbi_zlib_decode_noheader_buffer(char* obuffer, int olen, const char* ibuffer, int ilen);  // stb_image, compiled once by nanovg

namespace confluence {
namespace stems {

std::string sha256(const uint8_t* p, size_t n) {
	static const uint32_t k[64] = {
	    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
	uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
	auto turn = [](uint32_t x, int s) { return (x >> s) | (x << (32 - s)); };
	auto block = [&](const uint8_t* b) {
		uint32_t w[64], a[8];
		for (int i = 0; i < 16; i++) w[i] = bytes::be32(b + 4 * i);
		for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (turn(w[i - 15], 7) ^ turn(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (turn(w[i - 2], 17) ^ turn(w[i - 2], 19) ^ (w[i - 2] >> 10));
		std::copy(h, h + 8, a);
		for (int i = 0; i < 64; i++) {
			const uint32_t t = a[7] + (turn(a[4], 6) ^ turn(a[4], 11) ^ turn(a[4], 25)) + ((a[4] & a[5]) ^ (~a[4] & a[6])) + k[i] + w[i];
			const uint32_t u = (turn(a[0], 2) ^ turn(a[0], 13) ^ turn(a[0], 22)) + ((a[0] & a[1]) ^ (a[0] & a[2]) ^ (a[1] & a[2]));
			for (int j = 7; j > 0; j--) a[j] = a[j - 1];
			a[4] += t, a[0] = t + u;
		}
		for (int i = 0; i < 8; i++) h[i] += a[i];
	};
	size_t at = 0;
	for (; at + 64 <= n; at += 64) block(p + at);
	uint8_t end[128] = {};
	const size_t left = n - at, size = left < 56 ? 64 : 128;
	if (left) std::memcpy(end, p + at, left);
	end[left] = 0x80;
	for (int i = 0; i < 8; i++) end[size - 1 - size_t(i)] = uint8_t((uint64_t(n) * 8) >> (8 * i));
	block(end);
	if (size == 128) block(end + 64);
	char t[65];
	for (int i = 0; i < 8; i++) std::snprintf(t + 8 * i, 9, "%08x", h[i]);
	return t;
}

bool unpackModel(const std::string& archive, const std::string& to, std::string& why, bool* wrong, const std::atomic<bool>* stop) {
	auto no = [&](const char* w) { why = w; return false; };
	auto other = [&](const char* w) { if (wrong) *wrong = true; return no(w); };
	if (wrong) *wrong = false;
	try {
		std::vector<uint8_t> in, out;
		{
			bytes::In f(archive);
			if (!f) return no("the file is not there");
			if (f.size != kSize) return other("this is not Deezer's file: its size differs");
			in = f.part(0, f.size, f.size);
		}
		if (int64_t(in.size()) != kSize) return no("the file cannot be read now");
		if (sha256(in.data(), in.size()) != kSum) return other("this is not Deezer's file: its checksum differs");
		if (stop && *stop) return no("given up");
		if (in[0] != 31 || in[1] != 139 || in[2] != 8) return no("the archive is not what was expected");
		size_t at = 10;
		if (in[3] & 4) at += 2u + bytes::le16(&in[at]);
		for (int bit : {8, 16})
			if (in[3] & bit) { while (in[at]) at++; at++; }
		if (in[3] & 2) at += 2;
		out.resize(size_t(bytes::le32(&in[in.size() - 4])));
		if (stbi_zlib_decode_noheader_buffer(reinterpret_cast<char*>(out.data()), int(out.size()), reinterpret_cast<const char*>(&in[at]), int(in.size() - at - 8)) != int(out.size())) return no("the archive is not what was expected");
		std::vector<uint8_t>().swap(in);
		if (stop && *stop) return no("given up");
		Slice index, data;
		for (size_t p = 0; p + 512 <= out.size() && out[p];) {  // a tar: a head of 512 bytes, the file, up to the next 512
			const std::string name = bytes::fileName(std::string(reinterpret_cast<const char*>(&out[p]), strnlen(reinterpret_cast<const char*>(&out[p]), 100)));
			size_t n = 0;
			for (int i = 124; i < 136; i++)
				if (const uint8_t c = out[p + size_t(i)]; c >= '0' && c <= '7') n = n * 8 + (c - '0');
			p += 512;
			if (n > out.size() - p) return no("the archive is not what was expected");
			if (name == "model.index") index = {&out[p], n};
			if (name == "model.data-00000-of-00001") data = {&out[p], n};
			p += (n + 511) / 512 * 512;
		}
		return convert(index, data, to, why);
	}
	catch (std::exception&) { return no("too big for the memory left"); }
}

// ---------------------------------------------------------------- the download

namespace {

/// What comes, written at the end of the file.
struct Into {
	FILE* f = nullptr;
	std::atomic<int64_t>& got;
	const std::atomic<bool>& stop;
	bool full = false;
	bool put(const void* p, size_t n) {
		if (got + int64_t(n) > kSize || std::fwrite(p, 1, n, f) != n) return full = true, false;
		got += int64_t(n);
		return !stop;
	}
};
bool open(const std::string& file, Into& to, bool on) {  // on: after what is there
	if (to.f) std::fclose(to.f), to.f = nullptr;
	if (on) {
#ifdef _WIN32
		try { to.f = _wfopen(std::filesystem::u8path(file).c_str(), L"ab"); }
		catch (...) {}
#else
		to.f = std::fopen(file.c_str(), "ab");
#endif
	}
	else to.f = bytes::openWrite(file), to.got = 0;
	return to.f != nullptr;
}

#ifdef _WIN32
/// One try. 0: all of it came; 1: cut; 2: refused.
int take(const std::string& file, Into& to) {
	struct Net { HINTERNET h; ~Net() { if (h) WinHttpCloseHandle(h); } operator HINTERNET() const { return h; } };
	const Net s{WinHttpOpen(L"Sylve", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
	if (!s) return 1;
	WinHttpSetTimeouts(s, 10000, 10000, 15000, 20000);
	std::wstring host, path;
	const std::string from = kFrom;
	const size_t a = from.find("//") + 2, b = from.find('/', a);
	host.assign(from.begin() + std::ptrdiff_t(a), from.begin() + std::ptrdiff_t(b)), path.assign(from.begin() + std::ptrdiff_t(b), from.end());
	const Net c{WinHttpConnect(s, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0)};
	const Net r{c ? WinHttpOpenRequest(c, L"GET", path.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr};
	if (!r) return 1;
	const std::wstring range = to.got > 0 ? L"Range: bytes=" + std::to_wstring(to.got.load()) + L"-\r\n" : L"";
	if (!WinHttpSendRequest(r, range.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : range.c_str(), DWORD(-1), nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr)) return 1;
	DWORD code = 0, size = sizeof code;
	if (!WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &size, nullptr)) return 1;
	if (code != 200 && code != 206) return code >= 500 || code == 429 ? 1 : 2;
	if (!open(file, to, code == 206 && to.got > 0)) return to.full = true, 1;
	std::vector<uint8_t> x(1 << 16);
	for (;;) {
		DWORD n = 0;
		if (to.stop || !WinHttpReadData(r, x.data(), DWORD(x.size()), &n)) return 1;
		if (!n) return to.got == kSize ? 0 : 1;
		if (!to.put(x.data(), n)) return 1;
	}
}
#else
size_t taken(char* p, size_t size, size_t n, void* to) { return static_cast<Into*>(to)->put(p, size * n) ? size * n : 0; }
/// By libcurl, opened only now (as app/host/Feedback.cpp). The numbers are those of curl/curl.h, which never change.
int take(const std::string& file, Into& to) {
	static void* lib = nullptr;
	for (const char* name : {"libcurl.so.4", "libcurl-gnutls.so.4", "/usr/lib/libcurl.4.dylib"})
		if (lib || (lib = dlopen(name, RTLD_NOW | RTLD_LOCAL))) break;
	if (!lib) return 2;
	auto init = reinterpret_cast<void* (*)()>(dlsym(lib, "curl_easy_init"));
	auto set = reinterpret_cast<int (*)(void*, int, ...)>(dlsym(lib, "curl_easy_setopt"));
	auto perform = reinterpret_cast<int (*)(void*)>(dlsym(lib, "curl_easy_perform"));
	auto cleanup = reinterpret_cast<void (*)(void*)>(dlsym(lib, "curl_easy_cleanup"));
	void* c = init && set && perform && cleanup ? init() : nullptr;
	if (!c) return 2;
	if (!open(file, to, to.got > 0)) return cleanup(c), to.full = true, 1;
	set(c, 10002, kFrom);             // URL
	set(c, 52, 1L);                   // FOLLOWLOCATION
	set(c, 45, 1L);                   // FAILONERROR
	set(c, 99, 1L);                   // NOSIGNAL: other threads play
	set(c, 78, 10L);                  // CONNECTTIMEOUT
	set(c, 19, 100L), set(c, 20, 20L);  // LOW_SPEED_LIMIT, LOW_SPEED_TIME
	set(c, 20011, taken), set(c, 10001, static_cast<void*>(&to));  // WRITEFUNCTION, WRITEDATA
	if (to.got > 0) set(c, 30116, (long long) to.got.load());      // RESUME_FROM_LARGE
	const int e = perform(c);
	cleanup(c);
	if (e == 33) return open(file, to, false), 1;  // RANGE_ERROR: from its first byte
	return e == 0 && to.got == kSize ? 0 : e == 22 ? 2 : 1;
}
#endif

}  // namespace

bool fetch(const std::string& file, std::atomic<int64_t>& got, const std::atomic<bool>& stop, std::string& why) {
	{ const bytes::In f(file); got = f ? f.size : 0; }
	if (got > kSize) got = 0;
	Into to{nullptr, got, stop};
	struct Close { Into& t; ~Close() { if (t.f) std::fclose(t.f); } } close{to};
	for (int turn = 0; got < kSize; turn++) {  // a line that drops is taken up again, five times without a byte
		const int64_t was = got;
		const int r = take(file, to);
		if (stop) return why = "given up", false;
		if (r == 0) break;
		if (to.full) return why = "no room left on the disk", false;
		if (r == 2) return why = "Deezer's server does not give this file any more", false;
		if (got > was + (1 << 20)) turn = 0;
		if (turn >= 4) return why = "the line dropped: ask again, it goes on from there", false;
		for (int k = 0; k < 20 * (turn + 1) && !stop; k++) std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	why.clear();
	return true;
}

}  // namespace stems
}  // namespace confluence
