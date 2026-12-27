#include "Porte.hpp"
#include "Robot.hpp"
#include <common.hpp>
#include <logger.hpp>
#include <string.hpp>
#ifdef _WIN32
#include <windows.h>
#else
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#endif
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace porte {
namespace {
struct Door {
	std::thread thread;
	std::atomic<bool> quit{false}, over{true};
#ifdef _WIN32
	std::atomic<DWORD> tid{0};  // its Windows thread: native_handle() is winpthreads' own number, not a HANDLE
#endif
	std::mutex lock;
	std::condition_variable said;
	std::string ask, answer;
	bool asked = false, answered = false;

#ifdef _WIN32
	/// One caller at a time: its text, then "LENGTH\n" and the answer.
	void serve(std::wstring path) {
		tid = GetCurrentThreadId();
		HANDLE p = CreateNamedPipeW(path.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE, PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 1 << 16, 1 << 16, 0, nullptr);
		if (p == INVALID_HANDLE_VALUE) WARN("Door: not open (%lu)", GetLastError());
		else INFO("Door open");
		while (p != INVALID_HANDLE_VALUE && !quit) {
			if (!ConnectNamedPipe(p, nullptr) && GetLastError() != ERROR_PIPE_CONNECTED) {
				DisconnectNamedPipe(p);
				if (!quit) Sleep(20);
				continue;
			}
			std::string text;
			char b[4096];
			for (DWORD n = 0; !quit;) {
				const bool all = ReadFile(p, b, sizeof(b), &n, nullptr);
				if (!all && GetLastError() != ERROR_MORE_DATA) { text.clear(); break; }
				text.append(b, n);
				if (all || text.size() > (1 << 20)) break;
			}
			if (!text.empty() && !quit) {
				std::unique_lock<std::mutex> l(lock);
				ask = text, asked = true, answered = false;
				said.wait(l, [&] { return answered || quit; });
				asked = false;
				const std::string out = std::to_string(answer.size()) + "\n" + answer;
				l.unlock();
				for (size_t at = 0; at < out.size() && !quit;) {
					DWORD n = 0;
					if (!WriteFile(p, out.data() + at, DWORD(std::min<size_t>(out.size() - at, 1 << 15)), &n, nullptr)) break;
					at += n;
				}
				if (!quit) FlushFileBuffers(p);
			}
			DisconnectNamedPipe(p);
		}
		if (p != INVALID_HANDLE_VALUE) CloseHandle(p);
		over = true;
	}
#else
	/// A tenth of a second at most: `quit` is looked at in between.
	static bool ready(int fd) {
		pollfd p{};
		p.fd = fd, p.events = POLLIN;
		return poll(&p, 1, 100) > 0;
	}
	/// One caller at a time: its text up to the end of what it sends (shutdown), then "LENGTH\n" and the answer.
	void serve(std::string path) {
		sockaddr_un a{};
		a.sun_family = AF_UNIX;
		int s = -1;
		if (path.size() < sizeof(a.sun_path)) {
			std::memcpy(a.sun_path, path.c_str(), path.size() + 1);
			const sockaddr* at = reinterpret_cast<const sockaddr*>(&a);
			// Another Sylve answers there: it keeps the name. One that crashed left its file: it goes.
			const int other = ::socket(AF_UNIX, SOCK_STREAM, 0);
			const bool taken = other >= 0 && ::connect(other, at, sizeof(a)) == 0;
			if (other >= 0) ::close(other);
			if (!taken) {
				::unlink(path.c_str());
				s = ::socket(AF_UNIX, SOCK_STREAM, 0);
				if (s >= 0 && (::bind(s, at, sizeof(a)) != 0 || ::chmod(path.c_str(), 0600) != 0 || ::listen(s, 8) != 0)) ::close(s), s = -1;
			}
		}
		if (s < 0) WARN("Door: not open (%s)", path.c_str());
		else INFO("Door open: %s", path.c_str());
		while (s >= 0 && !quit) {
			if (!ready(s)) continue;
			const int p = ::accept(s, nullptr, nullptr);
			if (p < 0) continue;
			std::string text;
			char b[4096];
			while (!quit && text.size() <= (1 << 20)) {
				if (!ready(p)) continue;
				const ssize_t n = ::read(p, b, sizeof(b));
				if (n < 0) text.clear();
				if (n <= 0) break;
				text.append(b, size_t(n));
			}
			if (!text.empty() && !quit) {
				std::unique_lock<std::mutex> l(lock);
				ask = text, asked = true, answered = false;
				said.wait(l, [&] { return answered || quit; });
				asked = false;
				const std::string out = std::to_string(answer.size()) + "\n" + answer;
				l.unlock();
				for (size_t at = 0; at < out.size() && !quit;) {
					const ssize_t n = ::write(p, out.data() + at, out.size() - at);  // SIGPIPE is ignored (main.cpp)
					if (n <= 0) break;
					at += size_t(n);
				}
			}
			::close(p);
		}
		if (s >= 0) ::close(s), ::unlink(path.c_str());
		over = true;
	}
#endif
};
Door door;
bool open = false, busy = false;
}  // namespace

#ifndef _WIN32
std::string place(const std::string& file) {
	for (const char* v : {"XDG_RUNTIME_DIR", "TMPDIR"})
		if (const char* d = std::getenv(v); d && *d) return std::string(d) + (d[std::strlen(d) - 1] == '/' ? "" : "/") + file;
	return "/tmp/" + std::to_string(getuid()) + "-" + file;
}
#endif
void close() {
	if (!open) return;
	{ std::lock_guard<std::mutex> l(door.lock); door.quit = true, door.answer.clear(); }
	door.said.notify_all();
#ifdef _WIN32
	const HANDLE h = OpenThread(THREAD_TERMINATE, FALSE, door.tid);
	for (int k = 0; k < 200 && !door.over; k++) {  // it waits for a caller: woken, a second at most
		if (h) CancelSynchronousIo(h);
		Sleep(5);
	}
	if (h) CloseHandle(h);
#else
	for (int k = 0; k < 200 && !door.over; k++) std::this_thread::sleep_for(std::chrono::milliseconds(5));
#endif
	open = false;
	if (!door.over) return door.thread.detach(), WARN("Door: left waiting");
	door.thread.join();
	INFO("Door closed");
}
void step(bool wanted, const std::string& name) {
	if (busy) return;  // a command plays: it steps the window itself
	if (!wanted) return close();
	if (!open) {
		if (!door.over) return;  // one left waiting still holds the name
		door.quit = false, door.over = false, door.asked = door.answered = false, open = true;
#ifdef _WIN32
		door.thread = std::thread([path = rack::string::UTF8toUTF16("\\\\.\\pipe\\" + name)] { door.serve(path); });
#else
		door.thread = std::thread([path = place(name + ".sock")] { door.serve(path); });
#endif
	}
	std::string text;
	{
		std::lock_guard<std::mutex> l(door.lock);
		if (!door.asked || door.answered) return;
		text = door.ask;
	}
	busy = true;
	const std::string out = robot::live(text);
	busy = false;
	{ std::lock_guard<std::mutex> l(door.lock); door.answer = out, door.answered = true; }
	door.said.notify_all();
}
}  // namespace porte
