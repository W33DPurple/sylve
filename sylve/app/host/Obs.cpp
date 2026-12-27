#include "Obs.hpp"
#include <common.hpp>
#include <logger.hpp>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <list>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace obs {
namespace {

#ifdef _WIN32
typedef SOCKET Sock;
const Sock kNone = INVALID_SOCKET;
void shut(Sock s) { closesocket(s); }
#else
typedef int Sock;
const Sock kNone = -1;
void shut(Sock s) { ::close(s); }
#endif

const char* const kPage = R"(<!doctype html>
<html lang="en"><meta charset="utf-8"><title>LUCIOLE</title>
<style>html,body{margin:0;height:100%;overflow:hidden;background:transparent}canvas{display:block;width:100%;height:100%;object-fit:cover}</style>
<canvas id="c"></canvas>
<script>
"use strict";
const c = document.getElementById("c"), over = location.pathname === "/over";
const g = c.getContext("webgl", {alpha: true, premultipliedAlpha: true, antialias: false, depth: false});
const shader = (kind, text) => { const s = g.createShader(kind); g.shaderSource(s, text); g.compileShader(s); if (!g.getShaderParameter(s, g.COMPILE_STATUS)) console.error(g.getShaderInfoLog(s)); return s; };
const pg = g.createProgram();
g.attachShader(pg, shader(g.VERTEX_SHADER, `attribute vec2 v; varying vec2 p; void main() { p = vec2(v.x * 0.5 + 0.5, 0.5 - v.y * 0.5); gl_Position = vec4(v, 0.0, 1.0); }`));
g.attachShader(pg, shader(g.FRAGMENT_SHADER, `precision highp float;
varying vec2 p; uniform sampler2D t; uniform vec2 s; uniform float over;
float at(float x, float y) { return texture2D(t, vec2((x + 0.5) / s.x, (y + 0.5) / (s.y * 1.5))).r; }
vec2 uv(vec2 c) { c = clamp(c, vec2(0.0), s * 0.5 - 1.0); return vec2(at(c.x * 2.0, s.y + c.y), at(c.x * 2.0 + 1.0, s.y + c.y)); }
void main() {
	vec2 q = p * s, h = q * 0.5 - 0.5, f = floor(h), k = h - f;
	float y = (at(floor(q.x), floor(q.y)) - 0.0627451) * 1.164384;
	vec2 c = mix(mix(uv(f), uv(f + vec2(1.0, 0.0)), k.x), mix(uv(f + vec2(0.0, 1.0)), uv(f + vec2(1.0, 1.0)), k.x), k.y) - 0.5019608;
	vec3 r = clamp(vec3(y + 1.792741 * c.y, y - 0.213249 * c.x - 0.532909 * c.y, y + 2.112402 * c.x), 0.0, 1.0);
	gl_FragColor = vec4(r, over > 0.5 ? max(r.r, max(r.g, r.b)) : 1.0);
}`));
g.linkProgram(pg); g.useProgram(pg);
g.bindBuffer(g.ARRAY_BUFFER, g.createBuffer());
g.bufferData(g.ARRAY_BUFFER, new Float32Array([-1, -1, 1, -1, -1, 1, 1, 1]), g.STATIC_DRAW);
g.enableVertexAttribArray(0); g.bindAttribLocation(pg, 0, "v"); g.linkProgram(pg); g.useProgram(pg);
g.vertexAttribPointer(0, 2, g.FLOAT, false, 0, 0);
g.bindTexture(g.TEXTURE_2D, g.createTexture());
for (const f of [g.TEXTURE_MIN_FILTER, g.TEXTURE_MAG_FILTER]) g.texParameteri(g.TEXTURE_2D, f, g.NEAREST);
for (const f of [g.TEXTURE_WRAP_S, g.TEXTURE_WRAP_T]) g.texParameteri(g.TEXTURE_2D, f, g.CLAMP_TO_EDGE);
g.pixelStorei(g.UNPACK_ALIGNMENT, 1);
g.uniform1f(g.getUniformLocation(pg, "over"), over ? 1 : 0);
const uS = g.getUniformLocation(pg, "s");
let tw = 0, th = 0;
function draw(w, h, px) {
	if (w !== tw || h !== th) {
		c.width = tw = w; c.height = th = h;
		g.viewport(0, 0, w, h); g.uniform2f(uS, w, h);
		g.texImage2D(g.TEXTURE_2D, 0, g.LUMINANCE, w, h * 3 / 2, 0, g.LUMINANCE, g.UNSIGNED_BYTE, px);
	}
	else g.texSubImage2D(g.TEXTURE_2D, 0, 0, 0, w, h * 3 / 2, g.LUMINANCE, g.UNSIGNED_BYTE, px);
	g.drawArrays(g.TRIANGLE_STRIP, 0, 4);
}
let ctl = null, soon = false, timer = 0;
async function run() {
	const side = (x, most) => Math.min(most, Math.max(64, Math.round(x * devicePixelRatio))) & ~3;
	ctl = new AbortController(); soon = false;
	try {
		const r = (await fetch("/image?w=" + side(innerWidth, 3840) + "&h=" + side(innerHeight, 2160), {signal: ctl.signal, cache: "no-store"})).body.getReader();
		const head = new Uint8Array(16);
		let hn = 0, px = null, n = 0, w = 0, h = 0;
		for (;;) {
			const {done, value} = await r.read();
			if (done) break;
			for (let o = 0; o < value.length;) {
				if (hn < 16) {
					const k = Math.min(16 - hn, value.length - o);
					head.set(value.subarray(o, o + k), hn); hn += k; o += k;
					if (hn < 16) continue;
					const d = new DataView(head.buffer);
					w = d.getUint32(4, true); h = d.getUint32(8, true); n = 0;
					if (!px || px.length !== w * h * 3 / 2) px = new Uint8Array(w * h * 3 / 2);
				}
				else {
					const k = Math.min(px.length - n, value.length - o);
					px.set(value.subarray(o, o + k), n); n += k; o += k;
					if (n === px.length) draw(w, h, px), hn = 0;
				}
			}
		}
	}
	catch (e) {}
	if (!soon) g.clearColor(0, 0, 0, 0), g.clear(g.COLOR_BUFFER_BIT);  // Sylve is closed: nothing hides what is behind
	setTimeout(run, soon ? 20 : 1000);
}
addEventListener("resize", () => { clearTimeout(timer); timer = setTimeout(() => { soon = true; if (ctl) ctl.abort(); }, 250); });
run();
</script>
)";

struct Frame {
	int w = 0, h = 0;
	uint32_t n = 0;
	std::vector<uint8_t> px;
};

struct Server {
	std::thread door;
	std::atomic<bool> quit{false}, refused{false};
	std::atomic<int> looks{0}, w{0}, h{0};
	std::mutex lock;
	std::condition_variable fresh;
	std::shared_ptr<Frame> last;                // under the lock
	std::vector<std::shared_ptr<Frame>> pool;   // the window's thread
	uint32_t count = 0;

	/// Something to read within `ms`?
	static bool ready(Sock s, int ms) {
		fd_set f;
		FD_ZERO(&f);
		FD_SET(s, &f);
		timeval t{ms / 1000, (ms % 1000) * 1000};
		return ::select(int(s) + 1, &f, nullptr, nullptr, &t) > 0;
	}
	static bool send(Sock s, const void* p, size_t n) {
		for (const char* c = static_cast<const char*>(p); n;) {
			const auto k = ::send(s, c, int(std::min<size_t>(n, 1 << 20)), 0);
			if (k <= 0) return false;
			c += k, n -= size_t(k);
		}
		return true;
	}
	static void answer(Sock s, const char* status, const char* type, const std::string& body) {
		const std::string head = std::string("HTTP/1.1 ") + status + "\r\nContent-Type: " + type + "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
		if (send(s, head.data(), head.size())) send(s, body.data(), body.size());
	}
	/// What the page asks: "GET /image?w=..&h=.. HTTP/1.1" and its lines.
	void serve(Sock s) {
		std::string ask;
		char b[2048];
		const auto from = std::chrono::steady_clock::now();
		while (!quit && ask.find("\r\n\r\n") == std::string::npos) {
			if (ask.size() > 16384 || std::chrono::steady_clock::now() - from > std::chrono::seconds(3)) return;
			if (!ready(s, 100)) continue;
			const auto n = ::recv(s, b, sizeof(b), 0);
			if (n <= 0) return;
			ask.append(b, size_t(n));
		}
		if (quit) return;
		std::string low = ask;
		for (char& c : low) c = char(std::tolower(uint8_t(c)));
		const std::string port = ":" + std::to_string(kPort) + "\r\n";
		// Only by its own name, and never for the page of another site.
		if ((low.find("\r\nhost: 127.0.0.1" + port) == std::string::npos && low.find("\r\nhost: localhost" + port) == std::string::npos) || low.find("\r\nsec-fetch-site: cross-site") != std::string::npos)
			return answer(s, "403 Forbidden", "text/plain", "Not for this page");
		const size_t a = ask.find(' '), e = ask.find(' ', a + 1);
		const std::string what = ask.compare(0, 4, "GET ") || e == std::string::npos ? "" : ask.substr(a + 1, e - a - 1);
		const std::string path = what.substr(0, what.find('?'));
		if (path == "/" || path == "/over") return answer(s, "200 OK", "text/html; charset=utf-8", kPage);
		if (path != "/image") return answer(s, "404 Not Found", "text/plain", "Nothing here");
		auto value = [&](const char* key, int most) {
			const size_t k = what.find(key);
			return std::max(64, std::min(most, k == std::string::npos ? 0 : std::atoi(what.c_str() + k + 2))) & ~3;
		};
		w = value("w=", 3840), h = value("h=", 2160), looks++;
		stream(s);
		looks--;
	}
	void stream(Sock s) {
		static const char head[] = "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
		if (!send(s, head, sizeof(head) - 1)) return;
		uint32_t seen = 0;
		while (!quit) {
			std::shared_ptr<Frame> f;
			{
				std::unique_lock<std::mutex> l(lock);
				fresh.wait_for(l, std::chrono::milliseconds(300), [&] { return quit || (last && last->n != seen); });
				f = last;
			}
			if (quit) return;
			if (ready(s, 0)) {  // the page says nothing more: it is gone
				char c;
				if (::recv(s, &c, 1, 0) <= 0) return;
			}
			if (!f || f->n == seen) continue;
			seen = f->n;
			uint32_t about[4] = {0x564C5953u, uint32_t(f->w), uint32_t(f->h), f->n};  // "SYLV"
			if (!send(s, about, sizeof(about)) || !send(s, f->px.data(), f->px.size())) return;
		}
	}
	static Sock listening() {
		const Sock s = ::socket(AF_INET, SOCK_STREAM, 0);
		if (s == kNone) return kNone;
		sockaddr_in a{};
		a.sin_family = AF_INET, a.sin_port = htons(uint16_t(kPort)), a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		const int yes = 1;
#ifdef _WIN32
		setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&yes), sizeof(yes));
#else
		setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif
		if (!::bind(s, reinterpret_cast<const sockaddr*>(&a), sizeof(a)) && !::listen(s, 8)) return s;
		return shut(s), kNone;
	}
	void run() {
#ifdef _WIN32
		WSADATA d;
		if (WSAStartup(MAKEWORD(2, 2), &d)) { refused = true; return; }
#endif
		// The port may be held a moment more by the Sylve just closed, OBS still at the other end: asked again.
		Sock s = kNone;
		for (int k = 0; !quit && (s = listening()) == kNone; k++) {
			if (!k) WARN("OBS: port %d is taken", kPort);
			refused = true;
			for (int n = 0; n < 10 && !quit; n++) std::this_thread::sleep_for(std::chrono::milliseconds(100));
		}
		refused = false;
		if (s != kNone) INFO("OBS: open, %s", address(false).c_str());
		const int yes = 1;
		struct Caller {
			std::thread t;
			std::atomic<bool> over{false};
		};
		std::list<Caller> all;
		while (!quit) {
			all.remove_if([](Caller& c) { return c.over ? c.t.join(), true : false; });
			if (!ready(s, 100)) continue;
			const Sock p = ::accept(s, nullptr, nullptr);
			if (p == kNone) continue;
			if (all.size() >= 8) { shut(p); continue; }
			const int room = 1 << 22;
			setsockopt(p, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<const char*>(&room), sizeof(room));
			setsockopt(p, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&yes), sizeof(yes));
#ifdef _WIN32
			const DWORD late = 2000;
#else
			const timeval late{2, 0};
#endif
			setsockopt(p, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&late), sizeof(late));
			Caller& c = all.emplace_back();
			c.t = std::thread([this, p, &c] { serve(p), shut(p), c.over = true; });
		}
		fresh.notify_all();
		for (Caller& c : all) c.t.join();
		if (s != kNone) shut(s);
#ifdef _WIN32
		WSACleanup();
#endif
	}
};
std::unique_ptr<Server> server;

}  // namespace

void close() {
	if (!server) return;
	server->quit = true, server->fresh.notify_all();
	server->door.join();
	server.reset();
	INFO("OBS: closed");
}
void step(bool open) {
	if (!open) return close();
	if (server) return;
	server = std::make_unique<Server>();
	server->door = std::thread([s = server.get()] { s->run(); });
}
bool wanted(int& w, int& h) {
	if (!server || server->looks <= 0) return false;
	w = server->w, h = server->h;
	return w > 0 && h > 0;
}
void give(const uint8_t* nv12, int w, int h) {
	if (!server) return;
	std::shared_ptr<Frame> f;
	for (auto& p : server->pool) if (p.use_count() == 1) f = p;  // nobody sends it any more
	std::atomic_thread_fence(std::memory_order_acquire);
	if (!f) {
		if (server->pool.size() >= 8) return;
		server->pool.push_back(f = std::make_shared<Frame>());
	}
	f->w = w, f->h = h, f->n = ++server->count;
	f->px.assign(nv12, nv12 + size_t(w) * size_t(h) * 3 / 2);
	{
		std::lock_guard<std::mutex> l(server->lock);
		server->last = f;
	}
	server->fresh.notify_all();
}
std::string address(bool over) { return "http://127.0.0.1:" + std::to_string(kPort) + (over ? "/over" : "/"); }
std::string state() {
	if (!server) return "off";
	if (server->refused) return "another program holds port " + std::to_string(kPort);
	if (server->looks <= 0) return "waits for OBS";
	return std::to_string(server->w) + " x " + std::to_string(server->h);
}

}  // namespace obs
