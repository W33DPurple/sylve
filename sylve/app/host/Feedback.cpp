#include "Feedback.hpp"
#include <rack.hpp>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <thread>
#include <windows.h>
#include <winhttp.h>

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
