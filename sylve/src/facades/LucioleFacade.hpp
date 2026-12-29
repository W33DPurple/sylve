#pragma once
// The panel of Push LUCIOLE (instruments/Luciole.cpp includes this file after
// the module, in its own translation unit): a strip of jacks on the left, and
// the image, drawn on the GPU.
//
// THE IMAGE. A rack::widget::OpenGlWidget (a framebuffer redrawn at every
// frame of Rack, on the UI thread). luciole::Stage (machines/luciole/
// Visual.hpp) holds what the image is at this frame, luciole::Renderer
// (machines/luciole/Render.hpp) draws it: GLSL 1.20 on Rack's OpenGL 2
// context, textures of its own. A shader that does not compile is written to
// Rack's log and its scene falls back to bars drawn without a shader.
//
// The data: the module's Look (double buffer, written by the audio thread),
// the ring of the sound (atomics). Nothing here touches the engine; the engine
// never calls here. Off screen, Rack does not draw the widget: no cost, unless
// the image is on another screen (LucioleScreen), drawn from step() then.
//
// CAPTURE (MACHINE > Capture, or the menu): the image covers the whole panel,
// the jacks and the labels are hidden (a cable plugged stays drawn by Rack).
// The width: the menu (16 to 120 HP), saved with the patch.
//
// (lot 0712) THE DRAWER, under the image (150 px; hidden in CAPTURE and by the
// menu, "editor".shown): MOD IN 1-4 with their trims and CV OUT 1-2 on the
// left, the panel's editor on the right (every tab of Device, LIVE; from
// 40 HP). GPU: a shader that fails when drawn is dropped (its scene draws
// bars, the log says it). (lot mot5) The size computed follows the time the
// graphics card takes (luciole::Quality): 6.5 ms an image, then fewer pixels.
//
// (lot 12) THE PICTURES: PNG and JPG files, or a folder, dropped anywhere on the
// panel, or opened by the menu; what could not be read is written over the image
// for a few seconds (LucioleWords), and in the menu.
#include "Editor.hpp"
#include "Facade.hpp"
#include "ModMenu.hpp"
#include "../core/ImageTap.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppImage.hpp"
#include "../core/AppSay.hpp"
#include "../core/AppSpot.hpp"
#endif
#include "../machines/luciole/Render.hpp"

#include <GLFW/glfw3.h>
#include <osdialog.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

const float kStripW = 5.f * RACK_GRID_WIDTH;  // the jacks' strip

void lucioleSay(const char* text, bool bad) {
	if (bad)
		WARN("%s", text);
	else
		INFO("%s", text);
}
/// A texture over the whole viewport (no shader: any context that shares it).
void lucioleShow(GLuint tex) {
	glUseProgram(0);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_STENCIL_TEST);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
	glBegin(GL_QUADS);
	glTexCoord2f(0.f, 0.f);
	glVertex2f(-1.f, -1.f);
	glTexCoord2f(1.f, 0.f);
	glVertex2f(1.f, -1.f);
	glTexCoord2f(1.f, 1.f);
	glVertex2f(1.f, 1.f);
	glTexCoord2f(0.f, 1.f);
	glVertex2f(-1.f, 1.f);
	glEnd();
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_TEXTURE_2D);
}

/// An image of iw x ih over all of w x h, cut to its shape.
static void lucioleCover(GLuint tex, int iw, int ih, int w, int h) {
	const float k = std::max(static_cast<float>(w) / iw, static_cast<float>(h) / ih);
	const int fw = static_cast<int>(std::ceil(iw * k)), fh = static_cast<int>(std::ceil(ih * k));
	glViewport((w - fw) / 2, (h - fh) / 2, fw, fh);
	lucioleShow(tex);
	glViewport(0, 0, w, h);
}

/// (lot mot5) The image alone in a window of its own (MACHINE 2/2 > Screen): over a
/// whole second screen, or a plain window (WINDOW, or when there is one screen).
/// It shares the textures of Rack's window; the main context is current again
/// after each call. Escape or a double click closes it.
struct LucioleScreen {
	GLFWwindow* win = nullptr;
	bool whole = false, closing = false;
	double clickAt = -1.0;
	GLFWmonitor* on = nullptr;  // the screen it covers

	static bool under(GLFWmonitor* m, GLFWwindow* main) {  // the centre of the main window is on it
		int wx, wy, ww, wh, mx, my;
		glfwGetWindowPos(main, &wx, &wy);
		glfwGetWindowSize(main, &ww, &wh);
		glfwGetMonitorPos(m, &mx, &my);
		const GLFWvidmode* v = glfwGetVideoMode(m);
		const int cx = wx + ww / 2, cy = wy + wh / 2;
		return v && cx >= mx && cx < mx + v->width && cy >= my && cy < my + v->height;
	}
	void open(bool screen2) {
		GLFWwindow* main = APP->window->win;
		GLFWmonitor* other = nullptr;
		if (screen2) {
			int n = 0;
			GLFWmonitor** all = glfwGetMonitors(&n);
			for (int i = 0; i < n && !other; i++)
				if (n > 1 && !under(all[i], main))
					other = all[i];
			if (!other)
				INFO("LUCIOLE: one screen only, the image in a window");
		}
		glfwDefaultWindowHints();
		glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
		glfwWindowHint(GLFW_FOCUSED, GLFW_FALSE);  // the keys stay the main window's
		glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);
		glfwWindowHint(GLFW_DECORATED, other ? GLFW_FALSE : GLFW_TRUE);
		glfwWindowHint(GLFW_FLOATING, other ? GLFW_TRUE : GLFW_FALSE);  // never the active window: the taskbar would stay over it
		int w = 960, h = 540, x = 0, y = 0;
		if (other) {
			const GLFWvidmode* v = glfwGetVideoMode(other);
			glfwGetMonitorPos(other, &x, &y);
			w = v->width;
			h = v->height;
		}
		win = glfwCreateWindow(w, h, "LUCIOLE", nullptr, main);
		glfwDefaultWindowHints();
		if (!win) {
			WARN("LUCIOLE: no window for the image");
			glfwMakeContextCurrent(main);
			return;
		}
		whole = other != nullptr;
		on = other;
		closing = false;
		if (other) {
			glfwSetWindowPos(win, x, y);
			glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
		}
		glfwSetWindowUserPointer(win, this);
		glfwSetKeyCallback(win, [](GLFWwindow* w2, int key, int, int action, int) {
			if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
				static_cast<LucioleScreen*>(glfwGetWindowUserPointer(w2))->closing = true;
		});
		glfwSetMouseButtonCallback(win, [](GLFWwindow* w2, int button, int action, int) {
			LucioleScreen* s = static_cast<LucioleScreen*>(glfwGetWindowUserPointer(w2));
			if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS)
				return;
			const double t = glfwGetTime();
			s->closing = s->closing || (s->clickAt > 0.0 && t - s->clickAt < 0.4);
			s->clickAt = t;
		});
		glfwMakeContextCurrent(win);
		glfwSwapInterval(0);  // the main window alone keeps the time
		glfwMakeContextCurrent(main);
		glfwShowWindow(win);
	}
	void close() {
		if (!win)
			return;
		glfwDestroyWindow(win);
		win = nullptr;
		if (APP && APP->window)
			glfwMakeContextCurrent(APP->window->win);
	}
	/// The screen it covers was unplugged: the system would move this window over the main one.
	bool lost() const {
		if (!whole)
			return false;
		int n = 0;
		GLFWmonitor** all = glfwGetMonitors(&n);
		for (int i = 0; i < n; i++)
			if (all[i] == on)
				return false;
		return true;
	}
	/// Its size in pixels; false: nothing to draw there now.
	bool size(int& w, int& h) const {
		if (!win || glfwGetWindowAttrib(win, GLFW_ICONIFIED))
			return false;
		glfwGetFramebufferSize(win, &w, &h);
		return w > 0 && h > 0;
	}
	void show(GLuint tex, int iw, int ih, int w, int h) {
		glfwMakeContextCurrent(win);
		lucioleCover(tex, iw, ih, w, h);
		glfwSwapBuffers(win);
		glfwMakeContextCurrent(APP->window->win);
	}
};

#ifdef PUSHRACK_APP
/// The framebuffer and the viewport of the window, put back at the end.
struct LucioleBound {
	GLint fbo = 0, vp[4] = {};
	LucioleBound() {
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
		glGetIntegerv(GL_VIEWPORT, vp);
	}
	~LucioleBound() {
		glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(fbo));
		glViewport(vp[0], vp[1], vp[2], vp[3]);
	}
	LucioleBound(const LucioleBound&) = delete;
	LucioleBound& operator=(const LucioleBound&) = delete;
};

/// (app) The small pictures of its page: the scenes in the colours of now, the photos. The scenes have a renderer of their
/// own, which borrows the programs of the one that plays and nothing else of it: a few images at each frame of the window,
/// one picture after the other, drawn again when the colours changed and rest.
struct LucioleSmalls {
	typedef luciole::Renderer R;
	static constexpr int kW = 192, kH = 108;
	struct Small {
		int scene = -1, variant = 0, pic = -1;
		R::Target t;
		uint32_t of = 0;     // what it was drawn from: the colours, the photo; 0: not yet
		double asked = 0.0;  // when the page drew it last
	};
	std::map<std::string, Small> all;
	uint32_t serial = 1;
	R ren{lucioleSay};
	R::Target work;  // the one being drawn
	std::unique_ptr<luciole::Stage> stage;
	std::unique_ptr<luciole::ScopeRing> tone;  // what they listen to
	luciole::Rng rng;
	luciole::Look look;
	Small* now = nullptr;
	uint32_t nowOf = 0, colours = 0;
	int frame = 0;
	double calm = 0.0, next = 0.0, last = 0.0;
	double cost = -1.0;  // the longest a program made the window wait, in seconds; -1: none did yet

	unsigned want(const std::string& name, int& w, int& h) {
		auto at = all.find(name);
		if (at == all.end()) {
			Small s;
			int a = -1, b = 0;
			if (std::sscanf(name.c_str(), "scene/%d/%d", &a, &b) == 2 && a >= 0 && a < luciole::SC_COUNT) {
				s.scene = a;
				s.variant = b & 3;
			}
			else if (std::sscanf(name.c_str(), "pic/%d", &a) == 1 && a >= 0 && a < luciole::kPictures)
				s.pic = a;
			else
				return 0;
			at = all.emplace(name, s).first;
		}
		at->second.asked = last = system::getTime();
		w = kW;
		h = kH;
		return at->second.of ? at->second.t.tex : 0;
	}
	/// Everything given back (the context is current), or gone with the context.
	void clear(bool gone) {
		if (gone)
			ren.forget();
		else {
			if (ren.tried)
				ren.release();
			R::free(work);
			for (auto& s : all)
				R::free(s.second.t);
		}
		work = R::Target();
		all.clear();
		now = nullptr;
		stage.reset();
		serial++;
	}
	static uint32_t mixed(uint32_t h, long v) { return (h ^ static_cast<uint32_t>(v)) * 16777619u; }
	/// The colours as the hand set them: what a cable moves does not count.
	static uint32_t coloursOf(const core::EditorLink& set, const luciole::Look& k) {
		const long pal = std::lround(set.shown(luciole::P_PALETTE));
		const bool key = set.shown(luciole::P_KEYFOLLOW) > 0.5f;
		uint32_t h = mixed(mixed(2166136261u, pal), key);
		h = mixed(h, std::lround(set.shown(luciole::P_HUE) * 64.f));
		h = mixed(h, std::lround(set.shown(luciole::P_SPREAD) * 32.f));
		h = mixed(h, std::lround(set.shown(luciole::P_SAT) * 32.f));
		if (key || pal == luciole::PL_GAMME)
			h = mixed(mixed(mixed(h, k.root), k.minor), static_cast<long>(k.keyRgb & 0xFFFFFF));
		return h | 1u;
	}
	/// What it should be drawn from: the scene IMAGE shows the first photo.
	uint32_t wantedOf(const Small& s, const luciole::Pictures& book) const {
		if (s.scene != luciole::SC_IMAGE)
			return colours;
		const luciole::PicturePtr p = book.get(0);
		return mixed(colours, p ? static_cast<long>(p->serial) : 0) | 1u;
	}
	/// The programs of a scene, all ready? One of them is started when none is on its way.
	bool there(R& live, int scene, double t) {
		int need[16], n = 0;
		need[n++] = R::PG_SCENE + scene;
		for (int p = R::PG_TRAIL; p <= R::PG_BEAM; p++)
			need[n++] = p;
		if (scene == luciole::SC_FOUGERE)
			need[n++] = R::PG_FERN;
		if (scene == luciole::SC_ATTRACT)
			need[n++] = R::PG_ATTRACT;
		if (scene == luciole::SC_CORAIL)
			need[n++] = R::PG_REACT;
		if (scene == luciole::SC_ENCRE)
			for (int p = R::PG_MOVE; p <= R::PG_GRAD; p++)
				need[n++] = p;
		bool ok = true;
		for (int i = 0; i < n; i++) {
			const int p = need[i];
			if (live.prog[p].state == 2)
				continue;
			if (live.prog[p].state == 3)
				return false;  // it never will
			ok = false;
			if (!live.parallel) {  // this driver makes the window wait: one, then a rest; none under a drag, none longer than an image while the music plays
				const bool plays = core::Registry::get().transport.running.load(std::memory_order_relaxed);
				if (t < next || (plays && (cost < 0.0 || cost > 0.016)) || APP->event->getDraggedWidget())
					return false;
				const double from = system::getTime();
				live.ready(p, true);
				const double end = system::getTime();
				cost = std::max(cost, end - from);
				next = end + std::max(2.0, 10.0 * (end - from));
				return false;
			}
			if (live.prog[p].state == 1)
				live.ready(p, false);
			else {
				bool busy = false;
				for (const R::Program& g : live.prog)
					busy = busy || g.state == 1;
				if (!busy)
					live.begin(p);
			}
		}
		return ok;
	}
	/// A chord of octaves that breathes, `n` the image.
	void sound(int n) {
		if (!tone)
			tone.reset(new luciole::ScopeRing);
		float amp[8];
		for (int j = 0; j < 8; j++)
			amp[j] = 0.30f * std::pow(0.72f, static_cast<float>(j)) * (0.55f + 0.45f * std::sin(static_cast<float>(n) * (0.19f + 0.06f * j) + 1.7f * j));
		for (int i = luciole::ScopeRing::kSize / 2; i < luciole::ScopeRing::kSize; i++) {  // the half that is read
			const float x = static_cast<float>(i) * 6.2831853f / 24000.f;
			float l = 0.f, r = 0.f;
			for (int j = 0; j < 8; j++) {
				const float f = 55.f * static_cast<float>(1 << j) * (1.f + 0.013f * j);
				l += amp[j] * std::sin(x * f);
				r += amp[j] * std::sin(x * f + 0.4f * j);
			}
			const float air = 0.02f * rng.bi();
			tone->l[i].store(l + air, std::memory_order_relaxed);
			tone->r[i].store(r - air, std::memory_order_relaxed);
		}
	}
	/// The scene as it is at first, its colours those of now, a sound that stays.
	void begin(Small& s, const luciole::Look& k, const core::EditorLink& set, const luciole::Pictures& book) {
		look = luciole::Look();
		for (int i = 0; i < luciole::P_COUNT; i++)
			look.v[i] = luciole::param(i).def;
		for (int r = 0; r < luciole::kRoutes; r++)
			for (int d = 0; d < luciole::D_COUNT; d++)
				look.v[luciole::cellParam(r, d)] = 0.f;
		for (int p : {luciole::P_PALETTE, luciole::P_HUE, luciole::P_SPREAD, luciole::P_SAT, luciole::P_KEYFOLLOW})
			look.v[p] = set.shown(p);
		look.v[luciole::P_SCENE] = static_cast<float>(s.scene);
		look.v[luciole::P_VARIANT] = static_cast<float>(s.variant);
		look.v[luciole::P_QUALITY] = 1.f;
		look.v[luciole::P_BRIGHT] = 0.85f;
		look.v[luciole::P_FEEDBACK] = 0.25f;
		look.v[luciole::P_SHAKE] = look.v[luciole::P_GRAIN] = look.v[luciole::P_PICFADE] = 0.f;
		look.band[luciole::B_SUB] = 0.22f;
		look.band[luciole::B_GRAVE] = 0.22f;
		look.band[luciole::B_MEDIUM] = 0.25f;
		look.band[luciole::B_AIGU] = 0.20f;
		look.kick = 0.35f;
		look.hat = 0.15f;
		look.centroid = look.level = 0.4f;
		look.barPhase = 0.9997f;  // at rest: no pulse of the beat
		look.beatPhase = 0.999f;
		look.root = k.root;
		look.minor = k.minor;
		look.keyRgb = k.keyRgb;
		stage.reset(new luciole::Stage);
		stage->book = &book;
		ren.cutWaits = ren.freshWaits = true;  // nothing of the one before
		now = &s;
		nowOf = wantedOf(s, book);
		frame = 0;
	}
	void draw(R& live) {
		const int sc = now->scene;
		const bool past = sc == luciole::SC_SPECTRE || sc == luciole::SC_DUNES;  // they show what was heard before
		const bool liquid = sc == luciole::SC_ENCRE || sc == luciole::SC_CORAIL, grows = sc == luciole::SC_MYCEL || sc == luciole::SC_LUCIOLE;
		const int images = past ? 130 : grows ? 90 : liquid ? 48 : 6, each = past ? 5 : grows ? 6 : 2;
		const LucioleBound bound;
		std::swap(ren.prog, live.prog);
		ren.init();
		ren.timers = false;        // the card's time is asked for the image that plays
		ren.warm = R::PG_COUNT;    // no program is started here
		ren.make(work, kW, kH, GL_RGBA8);
		const double from = system::getTime();
		for (int i = 0; i < each && frame < images && (i == 0 || system::getTime() - from < 0.004); i++, frame++) {  // 4 ms of a frame of the window at most
			if (frame == 0 || past)
				sound(frame);
			if (images > 20 && frame % 9 == 3 && frame < images - 12)
				look.kicks++;
			stage->advance(look, *tone, 24000.f, 1.f / 30.f, static_cast<float>(kW) / static_cast<float>(kH));
			if (past || liquid || frame >= images - 6)
				ren.draw(*stage, work.fbo, kW, kH);
		}
		std::swap(ren.prog, live.prog);
		if (frame < images)
			return;
		std::swap(work, now->t);
		now->of = nowOf;
		now = nullptr;
		stage.reset();
		serial++;
	}
	/// A photo, cut to the shape of the small pictures.
	void photo(Small& s, const luciole::Picture& p) {
		std::vector<uint8_t> px(static_cast<size_t>(kW) * kH * 4, 255);
		const float k = std::min(static_cast<float>(p.w) / kW, static_cast<float>(p.h) / kH), x0 = 0.5f * (p.w - kW * k), y0 = 0.5f * (p.h - kH * k);
		for (int y = 0; y < kH; y++)
			for (int x = 0; x < kW; x++) {
				int c[3] = {};
				for (int j = 0; j < 9; j++) {
					const int u = clamp(static_cast<int>(x0 + (x + (j % 3 + 0.5f) / 3.f) * k), 0, p.w - 1);
					const int v = clamp(static_cast<int>(y0 + (kH - 1 - y + (j / 3 + 0.5f) / 3.f) * k), 0, p.h - 1);
					const uint8_t* q = &p.rgba[4 * (static_cast<size_t>(v) * p.w + u)];
					for (int i = 0; i < 3; i++)
						c[i] += q[i];
				}
				for (int i = 0; i < 3; i++)
					px[4 * (static_cast<size_t>(y) * kW + x) + i] = static_cast<uint8_t>(c[i] / 9);
			}
		const LucioleBound bound;
		ren.make(s.t, kW, kH, GL_RGBA8);
		glBindTexture(GL_TEXTURE_2D, s.t.tex);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
		glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
		glBindTexture(GL_TEXTURE_2D, 0);
	}
	/// The photos read since, or taken away: one a frame.
	bool photos(const luciole::Pictures& book) {
		for (auto& a : all) {
			Small& s = a.second;
			if (s.pic < 0)
				continue;
			const luciole::PicturePtr p = book.get(s.pic);
			const uint32_t of = p && p->w > 0 && p->h > 0 ? p->serial : 0;
			if (of == s.of)
				continue;
			if (of)
				photo(s, *p);
			s.of = of;
			serial++;
			return true;
		}
		return false;
	}
	/// At each frame the page looks; `live` draws the image that plays.
	void step(R& live, const luciole::Look& k, const core::EditorLink& set, const luciole::Pictures& book) {
		const double t = system::getTime();
		const uint32_t c = coloursOf(set, k);
		if (c != colours) {
			colours = c;
			calm = t + 0.35;
		}
		if (all.empty() || photos(book) || !live.ok)
			return;
		bool left = false;
		if (!now && t >= calm)
			for (auto& a : all) {
				Small& s = a.second;
				if (s.scene < 0 || s.asked < last - 1.0 || s.of == wantedOf(s, book))
					continue;
				left = true;
				if (there(live, s.scene, t)) {
					begin(s, k, set, book);
					break;
				}
			}
		if (now)
			draw(live);
		else if (!left && t >= calm && ren.tried)
			ren.release();  // its textures: all is drawn
	}
};
#endif

/// The image.
#ifdef PUSHRACK_APP
struct LucioleView : widget::OpenGlWidget, core::ImageTap::View, appcore::Image {
#else
struct LucioleView : widget::OpenGlWidget, core::ImageTap::View {
#endif
	Luciole* module = nullptr;
	std::unique_ptr<luciole::Stage> stage{new luciole::Stage};
	luciole::Renderer ren{lucioleSay};
	luciole::Renderer::Target shown;  // the image of the other screen (the panel copies it)
	LucioleScreen screen;
	double lastTime = -1.0;
	bool outside = false;  // this frame's image is in `shown`
	luciole::Quality kept;  // the detail before a film
#ifdef PUSHRACK_APP
	// (app) Its page (core/AppImage.hpp): the size of its place there, for the frames to come; the small pictures.
	int pageW = 0, pageH = 0, pageFor = 0;
	LucioleSmalls smalls;
	void imageWant(int w, int h) override {
		pageW = w;
		pageH = h;
		pageFor = w > 0 && h > 0 ? 3 : 0;
	}
	unsigned imageNow(int& w, int& h) override {
		w = shown.w;
		h = shown.h;
		return outside && w > 0 && h > 0 ? shown.tex : 0;
	}
	unsigned imageSmall(const std::string& name, int& w, int& h) override { return smalls.want(name, w, h); }
	uint32_t imageSerial() override { return smalls.serial; }
	/// Does the page look? It says so at each frame.
	bool page(int& w, int& h) {
		if (pageFor <= 0)
			return false;
		pageFor--;
		w = pageW;
		h = pageH;
		return true;
	}
#else
	bool page(int&, int&) { return false; }
#endif

	void onContextCreate(const ContextCreateEvent& e) override {
		forgetGl();
		OpenGlWidget::onContextCreate(e);
	}
	void onContextDestroy(const ContextDestroyEvent& e) override {
		screen.close();
		forgetGl();  // the context and everything in it go
		OpenGlWidget::onContextDestroy(e);
	}
	~LucioleView() override {
		std::vector<core::ImageTap::View*>& all = core::ImageTap::get().views;
		all.erase(std::remove(all.begin(), all.end(), static_cast<core::ImageTap::View*>(this)), all.end());
		// The context is Rack's window: still alive when a module is removed.
		if (APP && APP->window) {
			screen.close();
			if (ren.tried) {
				ren.release();
				luciole::Renderer::free(shown);
			}
#ifdef PUSHRACK_APP
			smalls.clear(false);
#endif
		}
	}
	void forgetGl() {
		ren.forget();
		shown = luciole::Renderer::Target();
#ifdef PUSHRACK_APP
		smalls.clear(true);
#endif
	}

	/// The ring runs at half the engine's rate.
	static float ringRate() { return (APP->engine ? APP->engine->getSampleRate() : 48000.f) * 0.5f; }
	/// The image into `shown`.
	void render(int w, int h) {
		GLint bound = 0, vp[4];
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
		glGetIntegerv(GL_VIEWPORT, vp);
		ren.make(shown, w, h, GL_RGBA8);
		ren.draw(*stage, shown.fbo, w, h);
		glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(bound));
		glViewport(vp[0], vp[1], vp[2], vp[3]);
	}
	/// A film begins or ends.
	void patience(bool film) {
		if (film == ren.patient)
			return;
		if (film) {
			kept = stage->quality;
			stage->quality = luciole::Quality();
		}
		else
			stage->quality = kept;
		ren.patient = film;
	}
	unsigned image(int w, int h, float dt) override {
		if (!module)
			return 0;
		patience(core::ImageTap::get().film);
		const luciole::Look k = module->surface_->front();
		stage->advance(k, module->ring, ringRate(), dt, static_cast<float>(w) / static_cast<float>(h));
		render(w, h);
		return shown.tex;
	}

	// --- each frame, before drawing: what is heard, the time, the scenes of points --------
	void step() override {
		outside = false;
		core::ImageTap& tap = core::ImageTap::get();
		patience(tap.film);
		if (module && tap.film) {  // it asks for its images itself: the last one stays
			lastTime = system::getTime();
			outside = shown.tex != 0;
		}
		else if (module) {
			const double t = system::getTime();
			const float dt = lastTime < 0.0 ? 1.f / 60.f : static_cast<float>(t - lastTime);
			lastTime = t;
			const luciole::Look k = module->surface_->front();  // a copy (plain data)
			int w = 0, h = 0;
			const int want = static_cast<int>(std::lround(k.v[luciole::P_SCREEN]));
			wanted(want);
			const bool other = screen.size(w, h), asked = tap.w > 0 && tap.h > 0 && tap.give && !tap.views.empty() && tap.views.front() == this;
			int pw = 0, ph = 0;
			const bool paged = page(pw, ph), out = other || asked || paged;  // (app) its page looks at it: the size of the two others goes first
			const int iw = asked ? tap.w : other ? w : pw, ih = asked ? tap.h : other ? h : ph;
			const float aspect = out ? static_cast<float>(iw) / static_cast<float>(ih) : box.size.x / std::max(1.f, box.size.y);
			bool seen = out;  // (corr3) hidden (Sylve shows one machine): its time runs on, its image waits
			if (!seen) {
				const widget::Widget* w0 = this;
				while (w0 && w0->visible)
					w0 = w0->parent;
				seen = !w0;
			}
			if (seen)
				stage->advance(k, module->ring, ringRate(), dt, aspect);
			if (out) {
				render(iw, ih);
				outside = true;
			}
			if (asked)
				tap.give(shown.tex, iw, ih);
			if (other) {
				glFlush();  // the other context reads it
				screen.show(shown.tex, iw, ih, w, h);
			}
#ifdef PUSHRACK_APP
			if (paged)
				smalls.step(ren, k, module->surface_->editor, *module->pictures_);
#endif
		}
		OpenGlWidget::step();  // dirty: drawn again
	}
	int screenMode = 0;
	void wanted(int want) {
		if (screen.win && (screen.closing || glfwWindowShouldClose(screen.win) || screen.lost())) {
			module->askWindowOff.store(true, std::memory_order_relaxed);
			screen.close();
			screenMode = want;  // until the control says OFF
			return;
		}
		if (want == screenMode)
			return;
		screen.close();
		screenMode = want;
		if (want > 0)
			screen.open(want == 2);
	}

	void drawFramebuffer() override {
		const math::Vec size = getFramebufferSize();
		const int w = std::max(1, static_cast<int>(size.x)), h = std::max(1, static_cast<int>(size.y));
		if (!module) {
			glClearColor(0.f, 0.f, 0.f, 1.f);
			glClear(GL_COLOR_BUFFER_BIT);
			return;
		}
		if (outside) {  // the other screen's image, cut to the panel's shape
			lucioleCover(shown.tex, shown.w, shown.h, w, h);
			return;
		}
		GLint bound = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
		ren.draw(*stage, static_cast<GLuint>(bound), w, h);
	}
};

/// (lot 12) A few words over the image: a file that could not be read, how to bring
/// a picture. Never in CAPTURE, never on the other screen.
struct LucioleWords : widget::TransparentWidget {
	Luciole* module = nullptr;
	std::string said;
	double until = -1.0;
	void step() override {
		std::string note;
		if (module && module->pictures_->takeNote(note)) {
			said = note;
			until = system::getTime() + 7.0;
		}
		TransparentWidget::step();
	}
	void line(NVGcontext* vg, const char* text, float y, NVGcolor ink) {
		float b[4];
		nvgTextBounds(vg, box.size.x * 0.5f, y, text, nullptr, b);
		const float w = std::min(box.size.x - 8.f, b[2] - b[0] + 16.f);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, (box.size.x - w) * 0.5f, y - 10.f, w, 20.f, 4.f);
		nvgFillColor(vg, nvgRGBA(0, 0, 0, 0xB8));
		nvgFill(vg);
		nvgSave(vg);
		nvgIntersectScissor(vg, 4.f, y - 10.f, box.size.x - 8.f, 20.f);
		nvgFillColor(vg, ink);
		nvgText(vg, box.size.x * 0.5f, y, text, nullptr);
		nvgRestore(vg);
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			return;
		const pushluciole::Surface& s = *module->surface_;
		const bool now = until > system::getTime();
		const bool empty = s.shelf.count.load(std::memory_order_relaxed) == 0 && !module->pictures_->busy() &&
		                   std::lround(s.front().v[luciole::P_SCENE]) == luciole::SC_IMAGE;
		if (!now && !empty)
			return;
		std::shared_ptr<window::Font> font = APP->window->uiFont;
		if (!font || font->handle < 0)
			return;
		nvgFontFaceId(args.vg, font->handle);
		nvgFontSize(args.vg, 13.f);
		nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		if (now)
			line(args.vg, said.c_str(), box.size.y - 40.f, nvgRGB(0xFF, 0xC0, 0x60));
		if (empty)
			line(args.vg, "Drop pictures here: PNG, JPG, or a folder", box.size.y - 16.f, nvgRGB(0xE8, 0xE4, 0xC8));
	}
};

/// (lot 0712) The drawer under the image: the MOD bay (MOD IN 1-4 and their
/// trims, CV OUT 1-2) on the left, the panel's editor (facades/Editor.hpp) on
/// the right. Hidden in CAPTURE and by the menu ("editor".shown).
const float kDrawerH = 150.f;
const float kBayW = 150.f;
const float kEditorMinW = 220.f;  // narrower (16 / 24 HP): the bay alone
inline float bayCol(int i) { return kStripW + 6.f + 18.f + i * 34.f; }
const float kBayModY = 32.f, kBayLabelDy = 19.f, kBayTrimDy = 38.f, kBayOutY = 110.f;  // from the drawer's top

/// The panel behind: the strip of jacks and its words, the drawer (nothing in CAPTURE).
struct LuciolePanel : widget::TransparentWidget {
	Luciole* module = nullptr;
	bool drawer = true;  // the widget's layout
	bool clean() const { return module && module->params[Luciole::idOf(luciole::P_CLEAN)].getValue() > 0.5f; }
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRect(vg, 0, 0, box.size.x, box.size.y);
		nvgFillColor(vg, nvgRGB(0, 0, 0));
		nvgFill(vg);
		if (clean())
			return;
		// The strip: a moss bark.
		nvgBeginPath(vg);
		nvgRect(vg, 0, 0, kStripW, box.size.y);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, 0, 0, box.size.y, nvgRGB(0x1C, 0x24, 0x14), nvgRGB(0x0C, 0x10, 0x09)));
		nvgFill(vg);
		const float top = box.size.y - kDrawerH;
		if (drawer) {
			nvgBeginPath(vg);
			nvgRect(vg, kStripW, top, box.size.x - kStripW, kDrawerH);
			nvgFillPaint(vg, nvgLinearGradient(vg, 0, top, 0, box.size.y, nvgRGB(0x16, 0x1D, 0x10), nvgRGB(0x0A, 0x0E, 0x08)));
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgMoveTo(vg, kStripW, top + 0.5f);
			nvgLineTo(vg, box.size.x, top + 0.5f);
			nvgStrokeColor(vg, nvgRGB(0x3A, 0x48, 0x22));
			nvgStrokeWidth(vg, 1.f);
			nvgStroke(vg);
		}
		std::shared_ptr<window::Font> font = APP->window->uiFont;
		if (!font || font->handle < 0)
			return;
		nvgFontFaceId(vg, font->handle);
		nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		nvgFontSize(vg, 13.f);
		nvgFillColor(vg, nvgRGB(0xE8, 0xD8, 0x5A));
		nvgText(vg, kStripW * 0.5f, 16.f, "LUCIOLE", nullptr);
		nvgFontSize(vg, 8.f);
		nvgFillColor(vg, nvgRGB(0xBB, 0xC8, 0x9A));
		static const char* const labels[] = {"IN L", "IN R", "THRU L", "THRU R", "SUB", "LOW", "MID", "HIGH",
		                                     "KICK", "SNARE", "HATS", "BRILL", "RISE", "DROP"};
		for (int i = 0; i < 14; i++)
			nvgText(vg, jackX(i), jackY(i) - 15.f, labels[i], nullptr);
		if (drawer) {
			nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			nvgFillColor(vg, nvgRGB(0x9A, 0xA8, 0x7A));
			nvgText(vg, kStripW + 6.f, top + 10.f, "MOD IN", nullptr);
			nvgText(vg, kStripW + 6.f, top + kBayOutY - 22.f, "CV OUT", nullptr);
		}
		if (!module) {  // the module browser: a still of the image
			const float h = drawer ? top : box.size.y;
			nvgBeginPath(vg);
			nvgRect(vg, kStripW, 0, box.size.x - kStripW, h);
			nvgFillPaint(vg, nvgRadialGradient(vg, kStripW + (box.size.x - kStripW) * 0.5f, h * 0.5f, 10.f, h * 0.6f,
			                                   nvgRGB(0xE8, 0xE0, 0x60), nvgRGB(0x06, 0x10, 0x08)));
			nvgFill(vg);
		}
	}
	static float jackX(int i) { return i % 2 == 0 ? 19.f : 56.f; }
	static float jackY(int i) { return 52.f + (i / 2) * 46.f + (i >= 4 ? 10.f : 0.f); }
};

// --- (lot 0712) the panel's editor --------------------------------------------------------------
const facade::EditorButton kLucioleButtons[] = {
	{"FORET", "GEN: forest (mycelium, fern, fireflies)", pushluciole::PA_GEN + luciole::GS_FORET, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"PSY", "GEN: psy (tunnel, julia, plasma)", pushluciole::PA_GEN + luciole::GS_PSY, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"DARK", "GEN: dark", pushluciole::PA_GEN + luciole::GS_DARK, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"CHILL", "GEN: chill", pushluciole::PA_GEN + luciole::GS_CHILL, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"TRANCE", "GEN: trance", pushluciole::PA_GEN + luciole::GS_TRANCE, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"SPORE", "GEN: spore", pushluciole::PA_GEN + luciole::GS_SPORE, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"COSMOS", "GEN: cosmos", pushluciole::PA_GEN + luciole::GS_COSMOS, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"TRIBE", "GEN: tribe", pushluciole::PA_GEN + luciole::GS_TRIBE, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"MUTATE", "A few controls move (New)", pushluciole::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"< SCN", "The scene before (Left)", pushluciole::PA_SCENE_BACK, facade::EB_BUTTON, -1, 0, false},
	{"SCN >", "The scene after (Right)", pushluciole::PA_SCENE_NEXT, facade::EB_BUTTON, -1, 0, false},
	{"IMAGE", "Open a picture, PNG or JPG (or drop files, or a folder, on the panel)", pushluciole::PA_PIC_OPEN, facade::EB_BUTTON, -1, 0, false},
	{"IMG >", "The next picture", pushluciole::PA_PIC_NEXT, facade::EB_BUTTON, -1, 0, false},
	{"SAVE", "The controls into your bank (User)", pushluciole::PA_USER_SAVE, facade::EB_BUTTON, -1, 0, false},
	{"UNDO", "Undo", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
};
/// The width of a cell for an editor `w` px wide: eight a row, 26 to 48 px.
inline float lucioleCellW(float w) {
	float c = std::floor((w - 14.f) / core::kEditCols);
	return c < 26.f ? 26.f : (c > 48.f ? 48.f : c);
}
inline facade::EditorConfig lucioleEditor(Luciole* module, float w) {
	facade::EditorConfig c;
	pushluciole::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushluciole::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.element[0] = nvgRGB(0xE8, 0xD8, 0x5A);
	c.bg = nvgRGB(0x0C, 0x10, 0x09);
	c.plate = nvgRGB(0x1C, 0x24, 0x14);
	c.ink = nvgRGB(0xE8, 0xE4, 0xC8);
	c.dim = nvgRGB(0x8A, 0x98, 0x6A);
	c.off = nvgRGB(0x1E, 0x24, 0x16);
	c.tabDim = nvgRGB(0x5A, 0x5A, 0x28);
	c.liveInk = nvgRGB(0xC8, 0xE0, 0x9A);
	c.metrics.cellW = lucioleCellW(w);
	c.metrics.gapX = 16.f;
	c.build = [](core::EditorTable& t) { pushluciole::editorBuild(t); };
	c.key = []() { return 1u; };
	c.format = [](const core::EditCell& cell, float v, char* out, size_t size) {
		int id = cell.t.ref;
		if (id == pushluciole::kEditAutoStore)
			std::snprintf(out, size, "%s", v > 0.5f ? "ON" : "off");
		else if (id >= 0 && id < luciole::P_COUNT)
			luciole::valueText(id, v, out, size);
		else
			core::editPlainText(cell, v, out, size);
	};
	c.buttons = kLucioleButtons;
	c.buttonCount = static_cast<int>(sizeof(kLucioleButtons) / sizeof(kLucioleButtons[0]));
	return c;
}

const facade::Help kLucioleHelp = {
	"LUCIOLE \xC2\xB7 the image of the music, inside Rack: it listens to Core's master (or its IN jacks) and draws; OBS captures Rack's window",
	"Nothing to patch: with no cable it listens to Push Core's master (it never changes the sound). IN L / R: anything else. "
	"The CV outputs give what it hears (bands, KICK, SNARE, HATS, brilliance, RISE, DROP); MOD IN 1-4 move its controls",
	{
		"Note: row 8 = the scenes: tap = MANDEL to FOUGERE, tap the pad lit again = the next variant (four), Shift + tap = the scene "
		"behind that pad (BULBE ATTRACT GROTTE CHAMPIS ETOILES SCOPE ENCRE SOUSBOIS; again: KALEIDO CHLADNI GRILLE CORAIL CELLULE DUNES "
		"MOIRE GLITCH; again: the first; a fourth time on the first pad: IMAGE), its name on the display while Shift is held; Left / Right go through the twenty-five. Row 7 = the events, held, the pressure their strength "
		"(FLASH INVERT FREEZE ZOOM STROBE SHAKE NOIR MIROIR; Shift + tap = latched); row 6 = the palettes (GAMME = the colour of "
		"Core's scale; Shift + tap = the eight behind: NEON BRASS SAKURA GLACE LAVE TOXINE LUNE VITRAIL); row 5 = the symmetry; rows 1-4 = the routing matrix (a row a source, a column a destination: tap = on / off, "
		"held + an encoder = how much, Shift + tap = the row's source). The strip = ENERGY. The encoders = the LIVE page "
		"(Zoom Speed Warp Detail Hue Feedbck BeatSync Depth until you put others there).",
		"Device: SCENE, REACT (the sources, the gain, the smoothing, the onsets, the depth; then a row of the matrix a page), "
		"COLOR, LIGHT (the halo, the relief, the loop that grows or turns, the prism, the grain, the time and the way of a change of scene), MOD (1/2 CV IN: what MOD 1-4 move and how much; 2/2 CV OUT: what CV OUT 1-2 give), MOTION, MACHINE "
		"(1/2 AUTO SCENE every n bars, a scene a drop, CAPTURE, INPUT, AUTO STORE; 2/2 LINK), +IMAGE (the pictures, the feedback loop).",
		"PICTURES: drop PNG or JPG files, or a folder, on the panel (or the button IMAGE, or this menu): 32 at most, found again with the patch. "
		"The scene IMAGE shows them four ways (Variant): alive, a kaleidoscope, a city of blocks, cut by the spectrum. In every other scene, "
		"+IMAGE 1/7: ImgLoop puts the picture into the loop, ImgWarp bends the scene by it, ImgTint gives the scene its colours, ImgPal draws the "
		"palette from it. NextOn = what brings the next one (the hand, a beat, bars, KICK, SNARE, DROP), Order, ImgFade. Rows 1-4 of the pads "
		"are the pictures while that page is up.",
		"THE LOOP (+IMAGE 2/7, 3/7): the image of before comes back under the new one, moved a little each time. Feedbck = how long it lasts; LpZoom LpTurn LpX LpY "
		"= how it moves; LpWarp = its own light bends it (left: it swirls); LpEcho = the image of a quarter, a half, one or two beats ago; LpEdge = what "
		"comes in past the edges; LpMix = the scene over it (MAX, ADD, SCREEN, DIFFER, KEY); LpHue LpSat LpSharp = its colours, blur or sharp; "
		"LpHold = it keeps itself alive when the scene goes dark; LpIn = how much of the scene enters; LpSym = folded each turn. 4-7/7 = its matrix: "
		"the same four sources as REACT, on the pads too while a loop page is up.",
		"LINK (MACHINE 2/2): Follow = a machine of the rack: its hits strike in place of the kick, its note turns the colour and chooses CHLADNI's "
		"figure, FolwAmt how much; MACHINE and NOTE are sources of the matrix too (REACT 1/5). RackScn = a scene of the rack that has no "
		"pattern here draws an image of its own on the bar (SCENE: another scene, your controls stay; GEN: a whole image; OFF: nothing moves). "
		"Quality AUTO = fewer pixels when the graphics card is late. Screen = the image alone on a second screen, or in a window; Escape or "
		"a double click closes it.",
		"The scene buttons are the 32 patterns, as everywhere. New = MUTATE, New held + a pad of row 1 = GEN in a style "
		"(FORET PSY DARK CHILL TRANCE SPORE COSMOS TRIBE; row 3: ACID TECHNO RAVE DUB AMBIENT DISCO GLITCH RITUEL), Shift + New = GEN again, Delete + New = back to the anchor "
		"(the last GEN, or what played before the first MUTATE); Undo = the last gesture.",
		"For the stream: the menu's Width (up to 120 HP) and CAPTURE (the image alone, no jack, no word, no editor), then crop Rack's "
		"window in OBS. The image is drawn on the graphics card: a shader that fails is said in Rack's log and its scene draws bars.",
		facade::kModHelp,
		facade::kEditorHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
	},
	false,
};

#ifdef PUSHRACK_APP
struct LucioleWidget : ModuleWidget, appcore::Does {
	/// (app) Back to the last GEN; the eight events at the top of its page (`word`: "0" let go, "1" held, "2" latched, or off
	/// again; `n` the event).
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		if (!m)
			return false;
		if (!std::strcmp(verb, "event") && n >= 0 && n < luciole::EV_COUNT)
			return m->surface_->editor.act(pushluciole::PA_EVENT, clamp(std::atoi(word), 0, 2) * 8 + n);
		if (!std::strcmp(verb, "state"))
			return said = pageState(), true;
		if (!std::strcmp(verb, "levels"))
			return said = pageLevels(), true;
		if (std::strcmp(verb, "anchor"))
			return false;
		if (!m->surface_->anchored)
			return said = "No GEN yet", false;
		return m->surface_->editor.act(pushluciole::PA_ANCHOR);
	}
	/// The events held and latched, wherever from (a bit each), the pictures: their names, 0 on its way, 1 read, 2 not read.
	std::string pageState() const {
		int held = 0, kept = 0;
		for (int e = 0; e < luciole::EV_COUNT; e++) {
			held |= m->surface_->evHeld[e] ? 1 << e : 0;
			kept |= m->surface_->evLatch[e] ? 1 << e : 0;
		}
		std::string o = "{\"held\":" + std::to_string(held) + ",\"kept\":" + std::to_string(kept) + ",\"pics\":[";
		const luciole::Pictures& book = *m->pictures_;
		for (int i = 0, n = std::min(book.count(), luciole::kPictures); i < n; i++)
			o += (i ? ",[" : "[") + appcore::quoted(book.name(i).c_str()) + (book.get(i) ? ",1]" : book.error(i).empty() ? ",0]" : ",2]");
		return o + "]}";
	}
	/// What it hears, as the matrices take it: the fourteen sources, 0 to 1.
	std::string pageLevels() const {
		const luciole::Look k = m->surface_->front();
		std::string o;
		char t[16];
		for (int s = 0; s < luciole::SRC_COUNT; s++) {
			std::snprintf(t, sizeof(t), s ? ",%.2f" : "%.2f", static_cast<double>(luciole::lookSource(k, s)));
			o += t;
		}
		return o;
	}
#else
struct LucioleWidget : ModuleWidget {
#endif
	Luciole* m = nullptr;
	LuciolePanel* panel = nullptr;
	LucioleView* view = nullptr;
	LucioleWords* words = nullptr;  // (lot 12)
	std::vector<PortWidget*> ports;     // the strip's
	std::vector<widget::Widget*> bay;   // (lot 0712) the drawer's: jacks, labels, trims
	facade::EditorWidget* editor = nullptr;
	int widthShown = -1;
	bool cleanShown = false, drawerShown = true;

	LucioleWidget(Luciole* module) {
		setModule(module);
		m = module;
		box.size = Vec(40 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
		panel = new LuciolePanel;
		panel->module = module;
		panel->box.size = box.size;
		addChild(panel);
		if (module) {
			view = new LucioleView;
			view->module = module;
			view->stage->book = module->pictures_.get();
			core::ImageTap::get().views.push_back(view);
			addChild(view);
			words = new LucioleWords;
			words->module = module;
			addChild(words);
		}
		auto in = [&](int i, int id) {
			PortWidget* p = createInputCentered<PJ301MPort>(Vec(LuciolePanel::jackX(i), LuciolePanel::jackY(i)), module, id);
			addInput(p);
			ports.push_back(p);
		};
		auto out = [&](int i, int id) {
			PortWidget* p = createOutputCentered<PJ301MPort>(Vec(LuciolePanel::jackX(i), LuciolePanel::jackY(i)), module, id);
			addOutput(p);
			ports.push_back(p);
		};
		in(0, Luciole::IN_L_INPUT);
		in(1, Luciole::IN_R_INPUT);
		out(2, Luciole::THRU_L_OUTPUT);
		out(3, Luciole::THRU_R_OUTPUT);
		for (int b = 0; b < luciole::B_COUNT; b++)
			out(4 + b, Luciole::BAND_OUTPUT + b);
		out(8, Luciole::KICK_OUTPUT);
		out(9, Luciole::CAISSE_OUTPUT);
		out(10, Luciole::CHARLEY_OUTPUT);
		out(11, Luciole::BRILL_OUTPUT);
		out(12, Luciole::MONTEE_OUTPUT);
		out(13, Luciole::DROP_OUTPUT);
		// (lot 0712) The drawer: the MOD bay, then the editor.
		const float top = box.size.y - kDrawerH;
		const NVGcolor ink = nvgRGB(0xE8, 0xE4, 0xC8);
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushluciole::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(bayCol(i), top + kBayModY);
			facade::ModJack<>* j = createInputCentered<facade::ModJack<>>(c, module, Luciole::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			bay.push_back(j);
			facade::ModLabel* l = facade::addModLabel(this, mod, table, i, Vec(c.x, c.y + kBayLabelDy), ink);
			l->box.size.x = 33.f;
			l->box.pos.x = c.x - 16.5f;
			bay.push_back(l);
			ParamWidget* t = createParamCentered<Trimpot>(Vec(c.x, c.y + kBayTrimDy), module, Luciole::MODAMT_PARAM + i);
			addParam(t);
			bay.push_back(t);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(bayCol(o), top + kBayOutY);
			facade::ModJack<>* j = createOutputCentered<facade::ModJack<>>(c, module, Luciole::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			bay.push_back(j);
			facade::ModLabel* l = facade::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, c.y + kBayLabelDy), ink);
			l->box.size.x = 33.f;
			l->box.pos.x = c.x - 16.5f;
			bay.push_back(l);
		}
		const float ew = editorW();
		editor = facade::addEditor(this, lucioleEditor(module, ew), Vec(kStripW + kBayW + 6.f, top + 4.f), Vec(std::max(ew, 1.f), kDrawerH - 8.f));
		layout();
	}
	float editorW() const { return box.size.x - kStripW - kBayW - 10.f; }
	void layout() {
		const bool clean = panel->clean();
		const bool drawer = !clean && (!m || m->drawerShown.load(std::memory_order_relaxed));
		panel->box.size = box.size;
		panel->drawer = drawer;
		if (view) {
			view->box.pos = clean ? Vec(0, 0) : Vec(kStripW, 0);
			view->box.size = Vec(box.size.x - (clean ? 0.f : kStripW), box.size.y - (drawer ? kDrawerH : 0.f));
			view->setDirty();
			words->box = view->box;
			words->setVisible(!clean);
		}
		for (PortWidget* p : ports)
			p->setVisible(!clean);
		for (widget::Widget* w : bay)
			w->setVisible(drawer);
		if (editor) {
			const float ew = editorW();
			editor->box.size.x = std::max(ew, 1.f);
			editor->cfg.metrics.cellW = lucioleCellW(ew);
			editor->setVisible(drawer && ew >= kEditorMinW);
		}
		cleanShown = clean;
		drawerShown = drawer;
	}
	void step() override {
		if (m) {
			int hp = m->widthHp.load(std::memory_order_relaxed);
			if (hp != widthShown) {
				widthShown = hp;
				box.size.x = hp * RACK_GRID_WIDTH;
				layout();
				if (parent && APP->scene && APP->scene->rack)
					APP->scene->rack->setModulePosForce(this, box.pos);  // the neighbours make room
			}
			const bool drawer = !panel->clean() && m->drawerShown.load(std::memory_order_relaxed);
			if (panel->clean() != cleanShown || drawer != drawerShown)
				layout();
			m->serviceUser();
			if (m->surface_->openAsked.exchange(false, std::memory_order_acq_rel))  // (lot 12) the button IMAGE
				openFile(m, true);
		}
		ModuleWidget::step();
	}
	/// (lot 12) The pictures: files and folders from the system's window, or dropped.
	static void openFile(Luciole* mod, bool add) {
		osdialog_filters* filters = osdialog_filters_parse("Picture:png,jpg,jpeg,PNG,JPG,JPEG");
		char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
		osdialog_filters_free(filters);
		if (path) {
			mod->openPictures({path}, add);
			std::free(path);
		}
	}
	static void openFolder(Luciole* mod) {
		char* path = osdialog_file(OSDIALOG_OPEN_DIR, nullptr, nullptr, nullptr);
		if (path) {
			mod->openPictures({path}, false);
			std::free(path);
		}
	}
	void onPathDrop(const PathDropEvent& e) override {
		std::vector<std::string> files;
		for (const std::string& p : e.paths)
			if (luciole::pictures::pictureFile(p) || system::isDirectory(p))
				files.push_back(p);
		if (!m || files.empty()) {
			ModuleWidget::onPathDrop(e);
			return;
		}
		m->openPictures(files, true);
		e.consume(this);
	}
	void appendContextMenu(ui::Menu* menu) override {
		Luciole* mod = dynamic_cast<Luciole*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kLucioleHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushluciole::modTable(), mod);  // (lot 0712)
		const int pics = mod->pictures_->count();  // (lot 12)
		menu->addChild(createSubmenuItem("Pictures", pics ? string::f("%d", pics) : "none", [mod](ui::Menu* sub) {
			sub->addChild(createMenuItem("Add a picture...", "PNG, JPG", [mod]() { openFile(mod, true); }));
			sub->addChild(createMenuItem("Open a folder of pictures...", "in their place", [mod]() { openFolder(mod); }));
			sub->addChild(createMenuLabel("Or drop files, or a folder, on the panel"));
			const int n = mod->pictures_->count();
			if (n == 0)
				return;
			sub->addChild(createMenuItem("Remove them all", "", [mod]() { mod->pictures_->clear(); }));
			sub->addChild(new ui::MenuSeparator);
			for (int i = 0; i < n; i++)
				sub->addChild(createCheckMenuItem(mod->pictures_->name(i), mod->pictures_->error(i), [mod, i]() { return mod->surface_->front().picture == i; },
				                                  [mod, i]() { mod->askPicture.store(i, std::memory_order_release); }));
		}));
		menu->addChild(createBoolMenuItem("Editor and MOD jacks under the image", "", [mod]() { return mod->drawerShown.load(); },
		                                  [mod](bool v) { mod->drawerShown.store(v); }));
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [mod]() { return mod->surface_->editor.follow.load(); },
		                                  [mod](bool v) { mod->surface_->editor.follow.store(v); }));
		menu->addChild(createSubmenuItem("Width", string::f("%d HP", mod->widthHp.load()), [mod](ui::Menu* sub) {
			static const int widths[] = {16, 24, 40, 60, 80, 100, 120};
			for (int w : widths)
				sub->addChild(createCheckMenuItem(string::f("%d HP", w), "", [mod, w]() { return mod->widthHp.load() == w; },
				                                  [mod, w]() { mod->widthHp.store(w); }));
		}));
		menu->addChild(createBoolMenuItem("CAPTURE: the image alone", "", [mod]() {
			return mod->params[Luciole::idOf(luciole::P_CLEAN)].getValue() > 0.5f;
		}, [mod](bool v) { mod->params[Luciole::idOf(luciole::P_CLEAN)].setValue(v ? 1.f : 0.f); }));
		menu->addChild(createSubmenuItem("The image on another screen", "", [mod](ui::Menu* sub) {  // (lot mot5)
			static const char* const names[] = {"Off", "A window", "The second screen (Escape = close)"};
			for (int i = 0; i < 3; i++)
				sub->addChild(createCheckMenuItem(names[i], "", [mod, i]() { return std::lround(mod->params[Luciole::idOf(luciole::P_SCREEN)].getValue()) == i; },
				                                  [mod, i]() { mod->params[Luciole::idOf(luciole::P_SCREEN)].setValue(static_cast<float>(i)); }));
		}));
		if (core::ImageTap::get().menu)
			core::ImageTap::get().menu(menu);
		menu->addChild(createSubmenuItem("GEN in a style", "", [mod](ui::Menu* sub) {
			for (int g = 0; g < luciole::GS_COUNT; g++)
				sub->addChild(createMenuItem(luciole::kGenNames[g], "", [mod, g]() { mod->askAction.store(g, std::memory_order_release); }));
		}));
		menu->addChild(createMenuItem("MUTATE", "New", [mod]() { mod->askAction.store(Luciole::kAskMutate, std::memory_order_release); }));
		menu->addChild(createMenuItem("Save the controls in the bank", "", [mod]() { mod->askAction.store(Luciole::kAskUserSave, std::memory_order_release); }));
		menu->addChild(createSubmenuItem("Load from the bank", "", [mod](ui::Menu* sub) {
			int n = mod->userBank_.count();
			if (n == 0)
				sub->addChild(createMenuLabel("(empty: save first)"));
			for (int i = 0; i < n; i++)
				sub->addChild(createMenuItem(mod->userBank_.name(i), "", [mod, i]() { mod->userBank_.askLoad(i); }));
		}));
	}
};

}  // namespace
