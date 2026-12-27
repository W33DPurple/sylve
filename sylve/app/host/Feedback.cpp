#include "Feedback.hpp"
#include <rack.hpp>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#else
#include <dlfcn.h>
#endif

namespace feedbackpost {
static std::atomic<int> now{0};
int state() { return now.load(); }
void seen() { if (now.load() > 1) now = 0; }

static std::string encode(const std::string& t) {
	std::string o;
	char h[4];
	for (unsigned char c : t) {
		if (c < 128 && std::isalnum(c)) o += char(c);
		else std::snprintf(h, sizeof h, "%%%02X", c), o += h;
	}
	return o;
}

#ifdef _WIN32
static bool post(std::string body) {
	bool ok = false;
	HINTERNET s = WinHttpOpen(L"Sylve", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
	if (!s) return false;
	WinHttpSetTimeouts(s, 8000, 8000, 10000, 10000);
	if (HINTERNET c = WinHttpConnect(s, L"docs.google.com", INTERNET_DEFAULT_HTTPS_PORT, 0)) {
		if (HINTERNET r = WinHttpOpenRequest(c, L"POST", L"/forms/d/e/1FAIpQLSc-iY8cuN8fzxHUn0HHa5tDgv_1vjrT0DKKbla4bduucwdxIA/formResponse", nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE)) {
			DWORD code = 0, size = sizeof code;
			ok = WinHttpSendRequest(r, L"Content-Type: application/x-www-form-urlencoded\r\n", DWORD(-1), body.data(), DWORD(body.size()), DWORD(body.size()), 0) &&
			     WinHttpReceiveResponse(r, nullptr) &&
			     WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &size, nullptr) && code == 200;
			WinHttpCloseHandle(r);
		}
		WinHttpCloseHandle(c);
	}
	WinHttpCloseHandle(s);
	return ok;
}
#else
static size_t drop(char*, size_t size, size_t n, void*) { return size * n; }

/// By libcurl, opened only now: a system without it keeps the message in feedback.txt (send), and Sylve opens all the same.
/// The numbers are those of curl/curl.h, which never change.
static bool post(std::string body) {
	void* lib = nullptr;
	for (const char* name : {"libcurl.so.4", "libcurl-gnutls.so.4", "/usr/lib/libcurl.4.dylib"})
		if ((lib = dlopen(name, RTLD_NOW | RTLD_LOCAL))) break;
	if (!lib) return false;
	auto init = reinterpret_cast<void* (*)()>(dlsym(lib, "curl_easy_init"));
	auto set = reinterpret_cast<int (*)(void*, int, ...)>(dlsym(lib, "curl_easy_setopt"));
	auto perform = reinterpret_cast<int (*)(void*)>(dlsym(lib, "curl_easy_perform"));
	auto info = reinterpret_cast<int (*)(void*, int, ...)>(dlsym(lib, "curl_easy_getinfo"));
	auto cleanup = reinterpret_cast<void (*)(void*)>(dlsym(lib, "curl_easy_cleanup"));
	if (!init || !set || !perform || !info || !cleanup) return false;
	void* c = init();
	if (!c) return false;
	set(c, 10002, "https://docs.google.com/forms/d/e/1FAIpQLSc-iY8cuN8fzxHUn0HHa5tDgv_1vjrT0DKKbla4bduucwdxIA/formResponse");  // URL
	set(c, 60, long(body.size()));  // POSTFIELDSIZE
	set(c, 10015, body.c_str());    // POSTFIELDS: a form, urlencoded, by default
	set(c, 20011, drop);            // WRITEFUNCTION: the page that answers is not read
	set(c, 52, 1L);                 // FOLLOWLOCATION, as WinHTTP
	set(c, 78, 8L);                 // CONNECTTIMEOUT, seconds
	set(c, 13, 20L);                // TIMEOUT
	set(c, 99, 1L);                 // NOSIGNAL: other threads play
	long code = 0;
	const bool ok = perform(c) == 0 && info(c, 0x200002, &code) == 0 && code == 200;  // RESPONSE_CODE
	cleanup(c);
	return ok;
}
#endif

void send(const Note& n) {
	int idle = 0;
	if (!now.compare_exchange_strong(idle, 1)) return;
	const std::string body = "entry.1344554141=" + encode(n.kind) + "&entry.1606346670=" + encode(n.message) + "&entry.1309020045=" + encode(n.contact) + "&entry.1100605682=" + encode(n.version);
	const std::string kept = rack::asset::user("feedback.txt");
	std::thread([=] {
		const bool ok = post(body);
		if (!ok)
			if (FILE* f = std::fopen(kept.c_str(), "ab")) std::fprintf(f, "%s | %s\n%s\n%s\n\n", n.kind.c_str(), n.version.c_str(), n.message.c_str(), n.contact.c_str()), std::fclose(f);
		now = ok ? 2 : 3;
	}).detach();
}
}  // namespace feedbackpost
