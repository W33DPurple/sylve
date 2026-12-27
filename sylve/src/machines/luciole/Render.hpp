#pragma once
// LUCIOLE's image drawn with OpenGL (2.0 and framebuffers: GLEW included before
// this file, a context current). No Rack here: facades/LucioleFacade.hpp draws
// with it in the panel and on a second screen, tools/luciole_planche.cpp on a
// hidden window. Everything in this file runs on the thread that draws.
//
// One image: the scene (Scenes.hpp, or points and lines over a background) at
// the size Quality allows -> the trails and the change of scene -> the halo ->
// the last pass, at the size shown. FREEZE: the last pass only. A scene whose
// program is still being compiled by the driver waits, the one before stays.
#include "Scenes.hpp"
#include "Shaders.hpp"
#include "Visual.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace luciole {

struct Renderer {
	enum Prog {
		PG_SCENE = 0,
		PG_TRAIL = SC_COUNT, PG_DOWN, PG_UP, PG_FINAL, PG_COPY, PG_SPRITE, PG_BEAM, PG_FERN, PG_ATTRACT,
		PG_MOVE, PG_CURL, PG_FORCE, PG_DIV, PG_PRESS, PG_GRAD, PG_REACT, PG_METER, PG_BLEND, PG_COUNT
	};
	enum Uni {
		U_RES, U_TIME, U_TRAVEL, U_ZOOM, U_WARP, U_SYM, U_DETAIL, U_VARIANT, U_ROT, U_FLOW, U_STEPS, U_MAXIT, U_SHAKE, U_BASS, U_MID,
		U_HIGH, U_LEVEL, U_KICK, U_RUN, U_SNARE, U_HAT, U_BUILD, U_DROP, U_KICKT, U_SNARET, U_DROPT, U_KICKN, U_SNAREN, U_HATN, U_BEAT, U_BAR,
		U_NOTE, U_NOTEON, U_LINK, U_MACH, U_PA, U_PB, U_PC, U_PD, U_PREV, U_HIST, U_WAVE, U_SIM, U_HISTROW, U_CENTER, U_SCALE, U_C, U_MODE,
		U_IMG, U_FROM, U_FB, U_TRZOOM, U_TRTURN, U_MIX, U_HOW, U_KALPOST, U_ADD, U_PX, U_FIRST, U_BLOOM, U_GLOW, U_RELIEF, U_CHROMA,
		U_GRAIN, U_VIGNET, U_BRIGHT, U_CONTRAST, U_INVERT, U_FLASH, U_NOIR, U_SEED, U_A, U_B, U_DT, U_DISS, U_SP, U_SV, U_SPN, U_CURL,
		U_LIFT, U_SEEDALL, U_PXSIZE, U_GAIN, U_ASPECT,
		U_OLD, U_METER, U_LPA, U_LPB, U_LPC, U_LPD, U_PIC, U_PICWAS, U_PICK, U_PICD, U_PICC, U_COUNT  // (lot 12)
	};
	static const char* uniName(int u) {
		static const char* const n[U_COUNT] = {
			"uRes", "uTime", "uTravel", "uZoom", "uWarp", "uSym", "uDetail", "uVariant", "uRot", "uFlow", "uSteps", "uMaxIt", "uShake", "uBass", "uMid",
			"uHigh", "uLevel", "uKick", "uRun", "uSnare", "uHat", "uBuild", "uDrop", "uKickT", "uSnareT", "uDropT", "uKickN", "uSnareN", "uHatN", "uBeat", "uBar",
			"uNote", "uNoteOn", "uLink", "uMach", "uPA", "uPB", "uPC", "uPD", "uPrev", "uHist", "uWave", "uSim", "uHistRow", "uCenter", "uScale", "uC", "uMode",
			"uImg", "uFrom", "uFb", "uTrZoom", "uTrTurn", "uMix", "uHow", "uKalPost", "uAdd", "uPx", "uFirst", "uBloom", "uGlow", "uRelief", "uChroma",
			"uGrain", "uVignet", "uBright", "uContrast", "uInvert", "uFlash", "uNoir", "uSeed", "uA", "uB", "uDt", "uDiss", "uSp", "uSv", "uSpN", "uCurl",
			"uLift", "uSeedAll", "uPxSize", "uGain", "uAspect",
			"uOld", "uMeter", "uLpA", "uLpB", "uLpC", "uLpD", "uPic", "uPicWas", "uPicK", "uPicD", "uPicC"};
		return n[u];
	}
	static const char* progName(int p) {
		static const char* const n[] = {"TRAIL", "DOWN", "UP", "FINAL", "COPY", "SPRITE", "BEAM", "FERN", "ATTRACTOR", "MOVE", "CURL", "FORCE", "DIV", "PRESS", "GRAD", "REACTION", "METER", "BLEND"};
		return p < SC_COUNT ? kVisualNames[p] : n[p - SC_COUNT];
	}
	struct Program {
		GLuint id = 0;
		GLint u[U_COUNT];
		uint8_t state = 0;  // 0 not asked, 1 the driver works, 2 ready, 3 failed
		bool checked = false;
	};
	struct Target {
		GLuint tex = 0, fbo = 0;
		int w = 0, h = 0;
	};
	typedef void (*Say)(const char* text, bool bad);
	Say say = nullptr;
	Program prog[PG_COUNT];
	bool tried = false, ok = false, floats = true, parallel = false, timers = false;
	bool patient = false;  // a film: every program is waited for, every image has all its detail
	Target img, trail[2], from, bloom[5], fluid[2], ink[2], curl, divergence, press[2], react[2];
	int now = 0, fl = 0, in = 0, pr = 0, re = 0;  // the front of each pair
	// (lot 12) ECHO: the last images of the loop, half as wide, and when; the measure of its light; the pictures.
	static constexpr int kEcho = 26, kPicTex = 6;
	Target echo[kEcho], meter[2];
	Target imgB, both;  // two scenes at once: the second, the two together
	bool freshBWaits = false;
	double echoAt[kEcho] = {}, clock = 0.0, echoIdle = 0.0;
	int echoHead = -1, echoFull = 0, me = 0;
	bool small = true;  // eleven bits a colour for the echoes
	struct PicTex {
		uint32_t serial = 0, used = 0;
		GLuint tex = 0;
	};
	PicTex picTex[kPicTex];
	GLuint picNow = 0, picWas = 0;  // this frame's
	GLuint histTex = 0, waveTex = 0, cloud = 0;
	GLuint query[4] = {};
	int queryScene[4] = {};
	bool queryOn[4] = {};
	int queryAt = 0;
	float gpuMs = -1.f;    // the last one known
	int drawnW = 0, drawnH = 0;
	bool cutWaits = false, freshWaits = true;
	int warm = 0;
	uint32_t frames = 0;
	static constexpr int kCloud = 120000;
	static constexpr int kPressSteps = 16;

	// --- the programs ---------------------------------------------------------------------------
	static void sources(int p, std::string& vert, std::string& frag) {
		using namespace glsl;
		const std::string common = std::string(kCommon), fc = common + kFragCommon;
		vert.clear();
		if (p < SC_COUNT)
			frag = fc + glsl::kScenes[p] + kSceneMain;
		else
			switch (p) {
				case PG_TRAIL: frag = fc + kTrail; break;
				case PG_DOWN: frag = fc + kDown; break;
				case PG_UP: frag = fc + kUp; break;
				case PG_FINAL: frag = fc + kFinal; break;
				case PG_COPY: frag = fc + kCopy; break;
				case PG_SPRITE: vert = kSpriteVert; frag = kSpriteFrag; break;
				case PG_BEAM: vert = kBeamVert; frag = kBeamFrag; break;
				case PG_FERN: vert = common + kCloudCommon + kFernVert; frag = kCloudFrag; break;
				case PG_ATTRACT: vert = common + kCloudCommon + kAttractVert; frag = kCloudFrag; break;
				case PG_MOVE: frag = fc + kFluidCommon + kFluidMove; break;
				case PG_CURL: frag = fc + kFluidCommon + kFluidCurl; break;
				case PG_FORCE: frag = fc + kFluidCommon + kFluidForce; break;
				case PG_DIV: frag = fc + kFluidCommon + kFluidDiv; break;
				case PG_PRESS: frag = fc + kFluidCommon + kFluidPress; break;
				case PG_GRAD: frag = fc + kFluidCommon + kFluidGrad; break;
				case PG_METER: frag = fc + kMeter; break;
			case PG_BLEND: frag = fc + kBlend; break;
				default: frag = fc + kFluidCommon + kReact; break;
			}
	}
	void tell(bool bad, const char* fmt, const char* a, const char* b) {
		if (!say)
			return;
		char t[1600];
		std::snprintf(t, sizeof(t), fmt, a, b);
		say(t, bad);
	}
	/// The driver starts on it (it answers in ready()).
	void begin(int p) {
		Program& g = prog[p];
		if (g.state)
			return;
		std::string vert, frag;
		sources(p, vert, frag);
		g.id = glCreateProgram();
		g.state = 1;
		auto add = [&](GLenum kind, const std::string& text) {
			if (text.empty())
				return;
			GLuint s = glCreateShader(kind);
			const char* c = text.c_str();
			glShaderSource(s, 1, &c, nullptr);
			glCompileShader(s);
			glAttachShader(g.id, s);
			glDeleteShader(s);  // it goes with the program
		};
		add(GL_VERTEX_SHADER, vert);
		add(GL_FRAGMENT_SHADER, frag);
		glLinkProgram(g.id);
	}
	/// Ready to draw? `wait`: ask the driver even if it has to finish now.
	bool ready(int p, bool wait) {
		Program& g = prog[p];
		if (g.state == 0)
			begin(p);
		if (g.state == 1) {
			if (!wait && !patient && parallel) {
				GLint done = 0;
				glGetProgramiv(g.id, GL_COMPLETION_STATUS_KHR, &done);
				if (!done)
					return false;
			}
			GLint good = 0;
			glGetProgramiv(g.id, GL_LINK_STATUS, &good);
			if (!good) {
				char log[1024] = {};
				GLuint s[2] = {};
				GLsizei n = 0;
				glGetAttachedShaders(g.id, 2, &n, s);
				for (int i = 0; i < n; i++) {
					GLint c = 0;
					glGetShaderiv(s[i], GL_COMPILE_STATUS, &c);
					if (!c) {
						glGetShaderInfoLog(s[i], sizeof(log) - 1, nullptr, log);
						tell(true, "LUCIOLE: shader %s does not compile: %s", progName(p), log);
					}
				}
				glGetProgramInfoLog(g.id, sizeof(log) - 1, nullptr, log);
				tell(true, "LUCIOLE: program %s does not link: %s", progName(p), log);
				drop(p);
				return true;
			}
			for (int u = 0; u < U_COUNT; u++)
				g.u[u] = glGetUniformLocation(g.id, uniName(u));
			g.state = 2;
		}
		return true;
	}
	bool good(int p) { return ready(p, true) && prog[p].state == 2; }
	void drop(int p) {
		if (prog[p].id)
			glDeleteProgram(prog[p].id);
		prog[p].id = 0;
		prog[p].state = 3;
	}
	/// A program that links but fails when drawn (a driver's limit): dropped, said once.
	void check(int p) {
		if (prog[p].checked)
			return;
		prog[p].checked = true;
		const GLenum e = glGetError();
		if (e == GL_NO_ERROR)
			return;
		char t[16];
		std::snprintf(t, sizeof(t), "0x%04X", static_cast<unsigned>(e));
		tell(true, "LUCIOLE: %s fails when drawn (GL error %s)", progName(p), t);
		glUseProgram(0);
		drop(p);
		drain();
	}
	static void drain() {
		for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; i++) {
		}
	}

	// --- the textures ---------------------------------------------------------------------------
	/// (lot 12) An echo: eleven bits a colour, a quarter of the memory of the others; the card refuses: as they are.
	void makeEcho(Target& t, int w, int h) {
		if (t.tex && t.w == w && t.h == h)
			return;
		if (small && floats && (GLEW_VERSION_3_0 || GLEW_EXT_packed_float)) {
			free(t);
			glGenTextures(1, &t.tex);
			glBindTexture(GL_TEXTURE_2D, t.tex);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_R11F_G11F_B10F, w, h, 0, GL_RGB, GL_FLOAT, nullptr);
			smooth(GL_CLAMP_TO_EDGE);
			glGenFramebuffers(1, &t.fbo);
			glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
			if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
				t.w = w;
				t.h = h;
				return;
			}
			drain();
			small = false;
		}
		make(t, w, h);
	}
	/// (lot 12) The texture of a picture (the last six stay on the card).
	GLuint pictureTexture(const Picture* p) {
		if (!p || p->w < 1)
			return 0;
		PicTex* at = &picTex[0];
		for (PicTex& t : picTex) {
			if (t.tex && t.serial == p->serial) {
				t.used = frames;
				return t.tex;
			}
			if (at->tex && (!t.tex || t.used < at->used))
				at = &t;
		}
		if (!at->tex)
			glGenTextures(1, &at->tex);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, at->tex);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
		glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, p->w, p->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p->rgba.data());
		smooth(GL_CLAMP_TO_EDGE);
		at->serial = p->serial;
		at->used = frames;
		return at->tex;
	}
	bool make(Target& t, int w, int h, GLenum format = GL_RGBA16F) {
		if (t.tex && t.w == w && t.h == h)
			return false;
		free(t);
		if (!floats)
			format = GL_RGBA8;
		glGenTextures(1, &t.tex);
		glBindTexture(GL_TEXTURE_2D, t.tex);
		glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, GL_RGBA, format == GL_RGBA8 ? GL_UNSIGNED_BYTE : GL_FLOAT, nullptr);
		smooth(GL_CLAMP_TO_EDGE);
		glGenFramebuffers(1, &t.fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE && floats) {
			floats = false;  // eight bits then: less light above white, the liquids do not run
			tell(false, "LUCIOLE: no float framebuffer%s%s, eight bits", "", "");
			return make(t, w, h, GL_RGBA8);
		}
		t.w = w;
		t.h = h;
		glClearColor(0.f, 0.f, 0.f, 1.f);
		glClear(GL_COLOR_BUFFER_BIT);
		return true;
	}
	static void smooth(GLint wrapT) {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);
	}
	static void free(Target& t) {
		if (t.fbo)
			glDeleteFramebuffers(1, &t.fbo);
		if (t.tex)
			glDeleteTextures(1, &t.tex);
		t = Target();
	}
	void init() {
		if (tried)
			return;
		tried = true;
		if (!GLEW_VERSION_2_0 || !(GLEW_VERSION_3_0 || GLEW_ARB_framebuffer_object)) {
			tell(true, "LUCIOLE: no OpenGL 2 with framebuffers%s%s: bars instead of the image", "", "");
			return;
		}
		drain();
		floats = GLEW_VERSION_3_0 || GLEW_ARB_texture_float;
		timers = GLEW_VERSION_3_3 || GLEW_ARB_timer_query;
		parallel = GLEW_KHR_parallel_shader_compile;
		if (parallel && glMaxShaderCompilerThreadsKHR)
			glMaxShaderCompilerThreadsKHR(2);  // two: the machines' sound keeps the others
		std::vector<float> zero(4 * 1024 * 128, 0.f);
		glGenTextures(1, &histTex);
		glBindTexture(GL_TEXTURE_2D, histTex);
		glTexImage2D(GL_TEXTURE_2D, 0, floats ? GL_RGBA16F : GL_RGBA8, Spectrum::kBands, Stage::kHistRows, 0, GL_RGBA, GL_FLOAT, zero.data());
		smooth(GL_REPEAT);
		glGenTextures(1, &waveTex);
		glBindTexture(GL_TEXTURE_2D, waveTex);
		glTexImage2D(GL_TEXTURE_2D, 0, floats ? GL_RGBA16F : GL_RGBA8, 512, 1, 0, GL_RGBA, GL_FLOAT, zero.data());
		smooth(GL_CLAMP_TO_EDGE);
		if (timers)
			glGenQueries(4, query);
		// The common ones: started together, the driver shares the work.
		for (int p = PG_TRAIL; p <= PG_BEAM; p++)
			begin(p);
		ok = true;
	}
	/// The context goes, with all it held.
	void forget() { *this = Renderer(say); }
	explicit Renderer(Say s = nullptr) : say(s) {
	}
	/// A context current: everything given back.
	void release() {
		for (Program& g : prog)
			if (g.id)
				glDeleteProgram(g.id);
		for (Target* t : {&img, &trail[0], &trail[1], &from, &bloom[0], &bloom[1], &bloom[2], &bloom[3], &bloom[4], &fluid[0], &fluid[1], &ink[0], &ink[1], &curl,
		                  &divergence, &press[0], &press[1], &react[0], &react[1], &meter[0], &meter[1], &imgB, &both})
			free(*t);
		for (Target& t : echo)
			free(t);
		for (PicTex& t : picTex)
			if (t.tex)
				glDeleteTextures(1, &t.tex);
		if (histTex)
			glDeleteTextures(1, &histTex);
		if (waveTex)
			glDeleteTextures(1, &waveTex);
		if (cloud)
			glDeleteBuffers(1, &cloud);
		if (query[0])
			glDeleteQueries(4, query);
		forget();
	}

	// --- one pass -------------------------------------------------------------------------------
	Program* cur = nullptr;
	int curId = -1;
	void f1(int u, float v) {
		if (cur->u[u] >= 0)
			glUniform1f(cur->u[u], v);
	}
	void f2(int u, float a, float b) {
		if (cur->u[u] >= 0)
			glUniform2f(cur->u[u], a, b);
	}
	void f3(int u, const float* v) {
		if (cur->u[u] >= 0)
			glUniform3f(cur->u[u], v[0], v[1], v[2]);
	}
	void f4(int u, float a, float b, float c, float d) {
		if (cur->u[u] >= 0)
			glUniform4f(cur->u[u], a, b, c, d);
	}
	void tex(int u, int unit, GLuint t) {
		if (cur->u[u] < 0)
			return;
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, t);
		glUniform1i(cur->u[u], unit);
	}
	/// The program and what every one may read, for an image w x h.
	bool use(int p, const Stage& s, int w, int h) {
		if (!good(p))
			return false;
		cur = &prog[p];
		curId = p;
		glUseProgram(cur->id);
		const float* v = s.k.v;
		f2(U_RES, static_cast<float>(w), static_cast<float>(h));
		f1(U_TIME, s.T);
		f1(U_TRAVEL, s.travel);
		f1(U_ZOOM, s.mods.zoom);
		f1(U_WARP, s.mods.warp);
		f1(U_SYM, static_cast<float>(s.mods.sym));
		f1(U_DETAIL, v[P_DETAIL]);
		f1(U_VARIANT, static_cast<float>(s.variant));
		f1(U_ROT, s.rot);
		f1(U_FLOW, v[P_FLOW]);
		const float few = std::min(1.f, static_cast<float>(s.quality.sixteenths[s.scene]) / 10.f);
		f1(U_STEPS, (54.f + 36.f * v[P_DETAIL]) * (0.7f + 0.3f * few));
		f1(U_MAXIT, 240.f * (0.5f + 0.5f * few));
		f2(U_SHAKE, s.shakeX, s.shakeY);
		f1(U_BASS, s.bass);
		f1(U_MID, s.mid);
		f1(U_HIGH, s.high);
		f1(U_LEVEL, clamp01(s.k.level * 2.f));
		f1(U_KICK, s.kick);
		f1(U_RUN, s.run);
		f1(U_SNARE, s.snare);
		f1(U_HAT, s.hat);
		f1(U_BUILD, s.build);
		f1(U_DROP, s.drop);
		f1(U_KICKT, s.kickT);
		f1(U_SNARET, s.snareT);
		f1(U_DROPT, s.dropT);
		f1(U_KICKN, static_cast<float>(s.kickN));
		f1(U_SNAREN, static_cast<float>(s.snareN));
		f1(U_HATN, static_cast<float>(s.hatN));
		f1(U_BEAT, s.k.beatPhase);
		f1(U_BAR, s.k.barPhase);
		f1(U_NOTE, s.k.note);
		f1(U_NOTEON, s.k.noteOn ? 1.f : 0.f);
		f1(U_LINK, s.k.link);
		if (cur->u[U_MACH] >= 0) {
			// No machine heard (another sound at the jacks): the bands stand for them.
			float m[kMachines], sum = 0.f;
			for (int i = 0; i < kMachines; i++)
				sum += m[i] = clamp01(s.k.mach[i] * 2.f);
			if (sum < 0.02f)
				for (int i = 0; i < kMachines; i++)
					m[i] = s.spec.bands[(i * 13) % Spectrum::kBands];
			glUniform1fv(cur->u[U_MACH], kMachines, m);
		}
		f3(U_PA, s.pal.a);
		f3(U_PB, s.pal.b);
		f3(U_PC, s.pal.c);
		f3(U_PD, s.pal.d);
		tex(U_HIST, 4, histTex);
		tex(U_WAVE, 5, waveTex);
		f1(U_HISTROW, (static_cast<float>(s.histRow) + 0.5f) / Stage::kHistRows);
		if (picNow) {  // (lot 12)
			tex(U_PIC, 6, picNow);
			tex(U_PICWAS, 7, picWas ? picWas : picNow);
			auto shape = [](const Picture* p) { return p ? static_cast<float>(p->w) / static_cast<float>(p->h) : 1.f; };
			const float k[3] = {shape(s.picNow.get()), shape(s.picWas ? s.picWas.get() : s.picNow.get()), picWas ? s.picMix * s.picMix * (3.f - 2.f * s.picMix) : 1.f};
			f3(U_PICK, k);
		}
		return true;
	}
	/// The four corners of the image, into the framebuffer bound.
	void quad() {
		if (!prog[curId].checked)
			drain();
		glBegin(GL_QUADS);
		glVertex2f(-1.f, -1.f);
		glVertex2f(1.f, -1.f);
		glVertex2f(1.f, 1.f);
		glVertex2f(-1.f, 1.f);
		glEnd();
		check(curId);
	}
	static void into(const Target& t) {
		glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
		glViewport(0, 0, t.w, t.h);
	}

	// --- the liquids ----------------------------------------------------------------------------
	/// ENCRE: the bass stirs, the kick bursts, the snare turns, the hats drip.
	void stepFluid(Stage& s, bool fresh) {
		if (!floats)
			return;
		const int vh = 160, vw = std::max(16, static_cast<int>(vh * s.aspect + 0.5f)), ih = 432, iw = std::max(16, static_cast<int>(ih * s.aspect + 0.5f));
		for (Target* t : {&fluid[0], &fluid[1], &press[0], &press[1], &curl, &divergence})
			make(*t, vw, vh);
		for (Target* t : {&ink[0], &ink[1]})
			make(*t, iw, ih);
		if (fresh)
			for (Target* t : {&fluid[0], &fluid[1], &press[0], &press[1], &ink[0], &ink[1]}) {
				into(*t);
				glClear(GL_COLOR_BUFFER_BIT);
			}
		const float dt = std::min(s.dt, 1.f / 30.f) * (0.5f + 0.9f * s.mods.speed);
		float sp[8][4] = {}, sv[8][4] = {}, cv[8][4] = {};
		int n = 0;
		auto splat = [&](float x, float y, float size, float how, float a, float b, float hue, float light) {
			if (n >= 8)
				return;
			sp[n][0] = x;
			sp[n][1] = y;
			sp[n][2] = size;
			sp[n][3] = how;
			sv[n][0] = a;
			sv[n][1] = b;
			float c[3];
			palColor(s.pal, hue, c);
			for (int i = 0; i < 3; i++)
				cv[n][i] = (c[i] + 0.04f) * light;
			n++;
		};
		const float t = s.T, push = dt * 60.f;
		for (int i = 0; i < 2; i++) {  // two brushes that wander
			const float a = t * (0.37f + 0.11f * i) + 3.1f * i, x = 0.5f + 0.30f * std::cos(a) + 0.08f * std::sin(2.3f * a), y = 0.5f + 0.30f * std::sin(1.31f * a);
			const float f = (0.012f + 0.09f * s.bass + 0.05f * s.mid) * push;
			splat(x, y, 0.045f + 0.03f * s.bass, 0.f, -std::sin(a) * f * 1.6f, std::cos(1.31f * a) * f * 1.6f, 0.08f + 0.45f * i + t * 0.02f, (0.006f + 0.045f * (i ? s.mid : s.bass)) * push);
		}
		if (s.kickT <= 0.f && s.dt > 0.f) {
			const float a = s.kickN * 2.4f, r = s.kickN % 4 ? 0.22f : 0.f;
			splat(0.5f + r * std::cos(a) / s.aspect, 0.5f + r * std::sin(a), 0.13f, 1.f, 1.4f * s.kick, 0.f, 0.15f + 0.13f * (s.kickN % 7), 1.0f * s.kick);
		}
		if (s.snareT <= 0.f && s.dt > 0.f)
			for (int i = 0; i < 2; i++)
				splat(i ? 0.78f : 0.22f, 0.5f + 0.2f * std::sin(s.snareN * 1.7f), 0.13f, -1.f, (i ? -1.4f : 1.4f) * s.snare, 0.f, 0.62f + 0.1f * (s.snareN % 5), 0.35f * s.snare);
		if (s.hat > 0.5f && s.dt > 0.f)
			for (int i = 0; i < 2; i++)
				splat(0.08f + 0.84f * s.rng.uni(), 0.1f + 0.8f * s.rng.uni(), 0.016f, 0.f, 0.2f * s.rng.bi(), -0.25f, s.rng.uni(), 0.5f * s.hat);
		auto pass = [&](int p, Target& to, GLuint a, GLuint b, const float (*val)[4], float diss) {
			if (!use(p, s, to.w, to.h))
				return;
			into(to);
			tex(U_A, 0, a);
			tex(U_B, 1, b);
			tex(U_SIM, 2, ink[in].tex);
			f2(U_PX, 1.f / vw, 1.f / vh);
			f1(U_DT, dt);
			f1(U_DISS, diss);
			f1(U_CURL, 0.6f + 5.f * s.mods.warp);
			f1(U_LIFT, s.variant == 1 ? 0.55f : 0.f);
			f1(U_SPN, static_cast<float>(val ? n : 0));
			if (val && n > 0) {
				if (cur->u[U_SP] >= 0)
					glUniform4fv(cur->u[U_SP], n, sp[0]);
				if (cur->u[U_SV] >= 0)
					glUniform4fv(cur->u[U_SV], n, val[0]);
			}
			quad();
		};
		pass(PG_MOVE, fluid[1 - fl], fluid[fl].tex, fluid[fl].tex, sv, std::exp(-dt * 0.55f));
		fl = 1 - fl;
		pass(PG_CURL, curl, fluid[fl].tex, 0, nullptr, 1.f);
		pass(PG_FORCE, fluid[1 - fl], fluid[fl].tex, curl.tex, nullptr, 1.f);
		fl = 1 - fl;
		pass(PG_DIV, divergence, fluid[fl].tex, 0, nullptr, 1.f);
		for (int i = 0; i < kPressSteps; i++) {
			pass(PG_PRESS, press[1 - pr], press[pr].tex, divergence.tex, nullptr, 1.f);
			pr = 1 - pr;
		}
		pass(PG_GRAD, fluid[1 - fl], fluid[fl].tex, press[pr].tex, nullptr, 1.f);
		fl = 1 - fl;
		for (int i = 0; i < n; i++)
			sp[i][3] = sp[i][3] > 0.5f ? 2.f : 0.f;  // the ink: laid down, the kick's as a flower
		pass(PG_MOVE, ink[1 - in], ink[in].tex, fluid[fl].tex, cv, std::exp(-dt * (1.1f - 0.9f * s.mods.feedback)));
		in = 1 - in;
	}
	/// CORAIL: the kick sows, the snare eats a hole that grows again.
	void stepReact(Stage& s, bool fresh) {
		if (!floats)
			return;
		const int h = 270, w = std::max(16, static_cast<int>(h * s.aspect + 0.5f));
		bool made = make(react[0], w, h, GL_RGBA32F);
		made = make(react[1], w, h, GL_RGBA32F) || made;
		static const float fk[4][3] = {{0.0545f, 0.0620f, 0.006f}, {0.0300f, 0.0620f, 0.004f}, {0.0100f, 0.0470f, 0.002f}, {0.0180f, 0.0510f, 0.003f}};
		const float* m = fk[s.variant & 3];
		const int steps = fresh || made ? 60 : 4 + static_cast<int>(14.f * clamp01(s.mods.speed) + 6.f * s.bass);
		if (s.dt <= 0.f && !(fresh || made))
			return;
		float sp[8][4] = {};
		int n = 0;
		if (s.kickT <= 0.f)
			for (int i = 0; i < 6; i++, n++) {
				sp[n][0] = s.rng.uni();
				sp[n][1] = s.rng.uni();
				sp[n][2] = 0.02f + 0.03f * s.rng.uni();
			}
		if (s.snareT <= 0.f) {
			sp[n][0] = 0.15f + 0.7f * s.rng.uni();
			sp[n][1] = 0.15f + 0.7f * s.rng.uni();
			sp[n][2] = 0.05f + 0.06f * s.snare;
			sp[n][3] = 1.f;
			n++;
		}
		for (int i = 0; i < steps; i++) {
			if (!use(PG_REACT, s, w, h))
				return;
			into(react[1 - re]);
			tex(U_A, 0, react[re].tex);
			f2(U_PX, 1.f / w, 1.f / h);
			f1(U_SEEDALL, (fresh || made) && i == 0 ? 1.f : 0.f);
			if (cur->u[U_MODE] >= 0)
				glUniform4f(cur->u[U_MODE], m[0] + 0.0035f * s.bass, m[1], m[2] * (0.4f + 1.2f * s.mods.warp), 0.f);
			f1(U_SPN, i == 0 ? static_cast<float>(n) : 0.f);
			if (i == 0 && n && cur->u[U_SP] >= 0)
				glUniform4fv(cur->u[U_SP], n, sp[0]);
			quad();
			re = 1 - re;
		}
	}

	// --- the scene ------------------------------------------------------------------------------
	void points(const Stage& s, int h) {
		const char* base = reinterpret_cast<const char*>(s.vtx);
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE);
		glEnableClientState(GL_VERTEX_ARRAY);
		glEnableClientState(GL_COLOR_ARRAY);
		glColorPointer(4, GL_FLOAT, sizeof(Vertex), base + 3 * sizeof(float));
		if (s.quads > 0 && good(PG_BEAM)) {
			glUseProgram(prog[PG_BEAM].id);
			glVertexPointer(3, GL_FLOAT, sizeof(Vertex), base);
			glDrawArrays(GL_QUADS, 0, s.quads);
		}
		if (s.points > 0 && good(PG_SPRITE)) {
			// The sizes are for an image 380 high: scaled here (the array is the stage's).
			glUseProgram(prog[PG_SPRITE].id);
			const float k = static_cast<float>(h) / 380.f;
			scaled.resize(static_cast<size_t>(s.points));
			for (int i = 0; i < s.points; i++) {
				scaled[i] = s.vtx[s.quads + i];
				scaled[i].t *= k;
			}
			base = reinterpret_cast<const char*>(scaled.data());
			glVertexPointer(3, GL_FLOAT, sizeof(Vertex), base);
			glColorPointer(4, GL_FLOAT, sizeof(Vertex), base + 3 * sizeof(float));
			glEnable(GL_VERTEX_PROGRAM_POINT_SIZE);
			glEnable(GL_POINT_SPRITE);
			glTexEnvi(GL_POINT_SPRITE, GL_COORD_REPLACE, GL_TRUE);
			glDrawArrays(GL_POINTS, 0, s.points);
			glDisable(GL_POINT_SPRITE);
			glDisable(GL_VERTEX_PROGRAM_POINT_SIZE);
		}
		glDisableClientState(GL_COLOR_ARRAY);
		glDisableClientState(GL_VERTEX_ARRAY);
		glDisable(GL_BLEND);
	}
	std::vector<Vertex> scaled;
	void drawCloud(int p, const Stage& s, int w, int h) {
		if (!cloud) {
			std::vector<float> r(static_cast<size_t>(kCloud) * 4);
			Rng g;
			for (float& x : r)
				x = g.uni();
			glGenBuffers(1, &cloud);
			glBindBuffer(GL_ARRAY_BUFFER, cloud);
			glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(r.size() * sizeof(float)), r.data(), GL_STATIC_DRAW);
		}
		if (!use(p, s, w, h))
			return;
		const float q = static_cast<float>(s.quality.sixteenths[s.scene]) / 16.f, px = static_cast<float>(w) * h;
		const int n = static_cast<int>(kCloud * (0.35f + 0.65f * s.k.v[P_DETAIL]) * q);
		f1(U_PXSIZE, static_cast<float>(h) / 640.f);
		f1(U_GAIN, std::min(1.2f, 0.42f * std::max(1.f, px / 2.07e6f) * 80000.f / static_cast<float>(n)));
		f1(U_ASPECT, s.aspect);
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE);
		glEnable(GL_VERTEX_PROGRAM_POINT_SIZE);
		glEnable(GL_POINT_SPRITE);
		glTexEnvi(GL_POINT_SPRITE, GL_COORD_REPLACE, GL_TRUE);
		glBindBuffer(GL_ARRAY_BUFFER, cloud);
		glEnableClientState(GL_VERTEX_ARRAY);
		glVertexPointer(4, GL_FLOAT, 0, nullptr);
		glDrawArrays(GL_POINTS, 0, n);
		glDisableClientState(GL_VERTEX_ARRAY);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glDisable(GL_POINT_SPRITE);
		glDisable(GL_VERTEX_PROGRAM_POINT_SIZE);
		glDisable(GL_BLEND);
	}
	/// No program: the spectrum as bars (the image stays alive).
	static void bars(const Stage& s) {
		glUseProgram(0);
		for (int b = 0; b < Spectrum::kBands; b++) {
			const float x0 = -1.f + 2.f * b / Spectrum::kBands, x1 = x0 + 1.6f / Spectrum::kBands, y1 = -1.f + 2.f * s.spec.bands[b];
			float c[3];
			palColor(s.pal, static_cast<float>(b) / Spectrum::kBands + s.T * 0.02f, c);
			glColor4f(c[0], c[1], c[2], 1.f);
			glBegin(GL_QUADS);
			glVertex2f(x0, -1.f);
			glVertex2f(x1, -1.f);
			glVertex2f(x1, y1);
			glVertex2f(x0, y1);
			glEnd();
		}
		glColor4f(1.f, 1.f, 1.f, 1.f);
	}
	void drawScene(Stage& s, bool fresh, int w, int h, const Target& to, bool again = false) {
		if (again)  // both scenes are the same one: its liquid moved already
			;
		else if (s.scene == SC_ENCRE)
			stepFluid(s, fresh);
		else if (s.scene == SC_CORAIL)
			stepReact(s, fresh);
		into(to);
		if (use(PG_SCENE + s.scene, s, w, h)) {
			tex(U_PREV, 0, trail[now].tex);
			tex(U_SIM, 2, s.scene == SC_CORAIL ? react[re].tex : ink[in].tex);
			double cx = 0.0, cy = 0.0, scale = 1.0;
			if (s.scene == SC_CHLADNI)
				cx = s.modeMix;
			else
				mandelView(s.variant, s.zoomPhase, s.mods.zoom, cx, cy, scale);
			f2(U_CENTER, static_cast<float>(cx), static_cast<float>(cy));
			f1(U_SCALE, static_cast<float>(scale));
			if (cur->u[U_MODE] >= 0)
				glUniform4fv(cur->u[U_MODE], 1, s.mode);
			const float tone[3] = {1.333f * s.k.v[P_SAT], 6.2831853f * (s.k.v[P_HUE] + s.k.v[P_HUEBEAT] * static_cast<float>(std::fmod(s.k.barNumber, 8.0)) * 0.125f + 0.12f * s.mods.route[D_HUE]), s.k.v[P_PICTINT]};
			f3(U_PICC, tone);
			static const float jc[4][2] = {{0.f, 0.f}, {-0.8f, 0.156f}, {-0.123f, 0.745f}, {-0.4f, 0.6f}};
			const float a = s.T * 0.3f + s.mods.route[D_WARP] * 1.5f, r = 0.7885f + 0.03f * s.mid;
			if (s.variant == 0)
				f2(U_C, r * std::cos(a), r * std::sin(a));
			else
				f2(U_C, jc[s.variant][0] + 0.05f * std::cos(a), jc[s.variant][1] + 0.05f * std::sin(a * 1.3f));
			quad();
		}
		if (prog[PG_SCENE + s.scene].state == 3) {
			glClear(GL_COLOR_BUFFER_BIT);
			bars(s);
			return;
		}
		if (s.scene == SC_FOUGERE)
			drawCloud(PG_FERN, s, w, h);
		else if (s.scene == SC_ATTRACT)
			drawCloud(PG_ATTRACT, s, w, h);
		else
			points(s, h);
	}

	/// The programs the scene needs, ready?
	bool sceneReady(int scene) {
		bool r = ready(PG_SCENE + scene, false);
		auto also = [&](int p) { r = ready(p, false) && r; };
		if (scene == SC_FOUGERE)
			also(PG_FERN);
		if (scene == SC_ATTRACT)
			also(PG_ATTRACT);
		if (scene == SC_ENCRE)
			for (int p = PG_MOVE; p <= PG_GRAD; p++)
				also(p);
		if (scene == SC_CORAIL)
			also(PG_REACT);
		for (int p = PG_TRAIL; p <= PG_BEAM; p++)
			also(p);
		return r;
	}

	/// One image, `outW` x `outH`, into the framebuffer `out` (its viewport from 0, 0).
	void draw(Stage& s, GLuint out, int outW, int outH) {
		init();
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		glDisable(GL_CULL_FACE);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_STENCIL_TEST);
		glDisable(GL_BLEND);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glClearColor(0.f, 0.f, 0.f, 1.f);
		if (!ok) {
			glBindFramebuffer(GL_FRAMEBUFFER, out);
			glViewport(0, 0, outW, outH);
			glClear(GL_COLOR_BUFFER_BIT);
			bars(s);
			return;
		}
		frames++;
		// The card's time of a few images ago.
		float told = -1.f;
		if (timers && queryOn[queryAt]) {
			GLint done = 0;
			glGetQueryObjectiv(query[queryAt], GL_QUERY_RESULT_AVAILABLE, &done);
			if (done) {
				GLuint64 ns = 0;
				glGetQueryObjectui64v(query[queryAt], GL_QUERY_RESULT, &ns);
				queryOn[queryAt] = false;
				gpuMs = static_cast<float>(static_cast<double>(ns) * 1e-6);
				if (queryScene[queryAt] == s.scene)
					told = gpuMs;
			}
		}
		const int quality = static_cast<int>(std::lround(s.k.v[P_QUALITY]));
		if (quality == 0 && !patient && s.dt > 0.f && (told >= 0.f || !timers))
			s.quality.frame(s.scene, told, s.dt);
		const bool timing = timers && !queryOn[queryAt];
		if (timing)
			glBeginQuery(GL_TIME_ELAPSED, query[queryAt]);

		cutWaits = cutWaits || s.cut;
		freshWaits = freshWaits || s.fresh;
		const bool here = sceneReady(s.scene);
		if (!here && cutWaits)
			s.mix = 0.f;  // the change waits for the driver
		int w, h;
		s.quality.size(s.scene, patient && quality == 0 ? 1 : quality, outW, outH, w, h);
		if (here && (!s.frozen || drawnW == 0)) {
			drawnW = w;
			drawnH = h;
			sound(s);
			picNow = pictureTexture(s.picNow.get());
			picWas = pictureTexture(s.picWas.get());
			if (cutWaits)
				std::swap(from, trail[now]);  // the image shown leaves
			make(img, w, h);
			for (int i = 0; i < 2; i++) {
				if (trail[i].tex && trail[i].w == w && trail[i].h == h)
					continue;
				Target was = trail[i];
				trail[i] = Target();
				make(trail[i], w, h);
				if (was.tex && !cutWaits && use(PG_COPY, s, w, h)) {  // another size: the trails go on
					into(trail[i]);
					tex(U_IMG, 0, was.tex);
					quad();
				}
				free(was);
			}
			if (cutWaits) {
				into(trail[now]);
				glClear(GL_COLOR_BUFFER_BIT);
				echoHead = -1;
				echoFull = 0;
			}
			cutWaits = false;
			// (lot 12) Two scenes at once: all of B, A is not drawn.
			freshBWaits = freshBWaits || s.freshB;
			const bool two = s.sceneB >= 0 && s.ab > 0.004f && ready(PG_BLEND, false) && sceneReady(s.sceneB);
			const bool drawA = !two || s.ab < 0.996f;
			if (drawA) {
				drawScene(s, freshWaits, w, h, img);
				freshWaits = false;
			}
			if (two) {
				make(imgB, w, h);
				make(both, w, h);
				const bool again = drawA && s.sceneB == s.scene;
				s.turnTo(true);
				drawScene(s, freshBWaits, w, h, imgB, again);
				s.turnTo(false);
				freshBWaits = false;
				if (use(PG_BLEND, s, w, h)) {
					into(both);
					tex(U_A, 0, drawA ? img.tex : imgB.tex);
					tex(U_B, 1, imgB.tex);
					f1(U_MIX, drawA ? s.ab : 0.f);
					f1(U_HOW, drawA ? std::round(s.k.v[P_ABHOW]) : 0.f);
					quad();
					std::swap(img, both);
				}
			}
			else if (s.sceneB < 0 && imgB.tex) {
				free(imgB);
				free(both);
			}
			trails(s, w, h);
			halo(s, w, h);
			s.first = false;
		}
		if (drawnW > 0)
			last(s, out, outW, outH);
		else {
			glBindFramebuffer(GL_FRAMEBUFFER, out);
			glViewport(0, 0, outW, outH);
			glClear(GL_COLOR_BUFFER_BIT);
		}
		if (timing) {
			glEndQuery(GL_TIME_ELAPSED);
			queryOn[queryAt] = true;
			queryScene[queryAt] = s.scene;
		}
		queryAt = (queryAt + 1) & 3;
		// The other scenes, one now and then, while the driver has its own threads for it.
		if (parallel && here && warm < PG_COUNT && frames % 20 == 0)
			begin(warm++);
		glUseProgram(0);
		for (int u = 9; u >= 0; u--) {
			glActiveTexture(GL_TEXTURE0 + u);
			glBindTexture(GL_TEXTURE_2D, 0);
		}
	}
	/// The spectrum's row and the wave.
	void sound(const Stage& s) {
		float row[4 * 512];
		for (int b = 0; b < Spectrum::kBands; b++)
			for (int c = 0; c < 4; c++)
				row[4 * b + c] = s.spec.bands[b];
		glActiveTexture(GL_TEXTURE0);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glBindTexture(GL_TEXTURE_2D, histTex);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, s.histRow, Spectrum::kBands, 1, GL_RGBA, GL_FLOAT, row);
		float peak = 0.05f;
		const float* m = s.mono + Stage::kRing - 512;
		for (int i = 0; i < 512; i++)
			peak = std::max(peak, std::fabs(m[i]));
		for (int i = 0; i < 512; i++)
			for (int c = 0; c < 4; c++)
				row[4 * i + c] = m[i] / peak;
		glBindTexture(GL_TEXTURE_2D, waveTex);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 512, 1, GL_RGBA, GL_FLOAT, row);
	}
	void trails(const Stage& s, int w, int h) {
		if (!use(PG_TRAIL, s, w, h))
			return;
		const float* v = s.k.v;
		const float dt = s.dt > 0.f ? s.dt : 1.f / 60.f;
		// (lot 12) The loop: `turn` seconds between two passes of the same light (one image, or the echo's time).
		clock += dt;
		const int beats = static_cast<int>(std::lround(v[P_LPTIME])), sym = kSymValues[static_cast<int>(std::lround(v[P_LPSYM])) & 7];
		const float late = beats > 0 ? clampTo(kLoopBeats[beats < LT_COUNT ? beats : LT_COUNT - 1] * 60.f / std::max(20.f, s.k.bpm), 0.05f, 4.f) : 0.f;
		const float turn = beats > 0 ? late : dt, *l = s.mods.loop;
		const bool moves = beats > 0 || l[L_X] != 0.f || l[L_Y] != 0.f || l[L_HUE] != 0.f || l[L_WARP] != 0.f || v[P_LPEDGE] > 0.5f || v[P_LPMIX] > 0.5f || v[P_LPSAT] != 0.f ||
		                   v[P_LPSHARP] != 0.f || v[P_LPHOLD] > 0.f || v[P_LPIN] < 1.f || sym > 1;
		float fb = pointScene(s.scene) ? 0.55f + 0.43f * v[P_TRAIL] : s.mods.feedback;
		if (moves)  // the loop is Feedbck's in the scenes of points too
			fb = std::max(fb, s.mods.feedback > 0.9f ? 0.9f + (s.mods.feedback - 0.9f) * 1.36f : s.mods.feedback);  // 100%: it lasts some seconds
		GLuint before = trail[now].tex, older = trail[now].tex;
		float between = 0.f, there = 1.f;
		if (beats > 0) {
			there = echoed(clock - late, before, older, between) ? 1.f : 0.f;
			echoIdle = 0.0;
		}
		else if (echoHead >= 0 && (echoIdle += dt) > 3.0) {  // ECHO off for a while: its memory goes back
			for (Target& t : echo)
				free(t);
			echoHead = -1;
			echoFull = 0;
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
		}
		into(trail[1 - now]);
		tex(U_IMG, 0, img.tex);
		tex(U_PREV, 1, before);
		tex(U_FROM, 2, from.tex ? from.tex : trail[now].tex);
		f1(U_FB, fb <= 0.f ? 0.f : beats > 0 ? fb * there : std::pow(fb, dt * 45.f));  // the same trail at 30 or 144 images a second
		f1(U_TRZOOM, std::exp(-l[L_ZOOM] * 1.3f * turn));
		f1(U_TRTURN, l[L_TURN] * 1.2f * turn);
		f1(U_MIX, from.tex ? s.mix : 1.f);
		f1(U_HOW, static_cast<float>(s.how));
		f1(U_KALPOST, pointScene(s.scene) && s.mods.sym > 1 ? 1.f : 0.f);
		f4(U_LPC, clamp01(v[P_LPHOLD]) * there, v[P_LPIN], static_cast<float>(sym), moves ? 1.f : 0.f);
		const float dose[3] = {l[L_IMAGE], l[L_IMGWARP], s.scene == SC_IMAGE ? 0.f : v[P_PICTINT]}, none[3] = {};
		f3(U_PICD, picNow ? dose : none);
		if (moves) {
			const float often = clamp01(turn * 60.f), sh = v[P_LPSHARP];
			f4(U_LPA, l[L_X] * 0.6f * turn, l[L_Y] * 0.6f * turn, l[L_WARP] * std::fabs(l[L_WARP]) * 0.30f * turn, std::round(v[P_LPEDGE]));
			f4(U_LPB, l[L_HUE] * std::fabs(l[L_HUE]) * 4.f * turn, std::exp(v[P_LPSAT] * 1.6f * turn), (sh < 0.f ? -sh * sh : 0.7f * sh * sh) * often, std::round(v[P_LPMIX]));
			const float d[3] = {between, beats > 0 ? 1.f : 0.f, 1.f + std::min(0.35f, 2.5f * turn)};
			f3(U_LPD, d);
			tex(U_OLD, 3, older);
			tex(U_METER, 8, meter[me].tex);
		}
		quad();
		now = 1 - now;
		if (moves)
			measure(s, turn);
		if (beats > 0)
			keepEcho(s, w, h, late);
	}
	/// (lot 12) The two images of the loop around the moment `t`. False: none yet.
	bool echoed(double t, GLuint& a, GLuint& b, float& k) const {
		if (echoFull <= 0)
			return false;
		int i = echoHead, after = echoHead;
		for (int n = 1; n < echoFull && echoAt[i] > t; n++) {
			after = i;
			i = (i + kEcho - 1) % kEcho;
		}
		a = echo[i].tex;
		b = echo[after].tex;
		const double span = echoAt[after] - echoAt[i];
		k = span > 1e-6 ? clamp01(static_cast<float>((t - echoAt[i]) / span)) : 0.f;
		return true;
	}
	void keepEcho(const Stage& s, int w, int h, float late) {
		const double every = late / (kEcho - 3.0);
		if (echoHead >= 0 && clock - echoAt[echoHead] < every)
			return;
		const int to = (echoHead + 1) % kEcho, ew = std::max(16, w / 2), eh = std::max(16, h / 2);
		makeEcho(echo[to], ew, eh);
		if (!use(PG_COPY, s, ew, eh))
			return;
		into(echo[to]);
		tex(U_IMG, 0, trail[now].tex);
		quad();
		echoHead = to;
		echoAt[to] = clock;
		echoFull = std::min(kEcho, echoFull + 1);
	}
	void measure(const Stage& s, float turn) {
		const bool made = make(meter[0], 1, 1) | make(meter[1], 1, 1);
		if (!use(PG_METER, s, 1, 1))
			return;
		into(meter[1 - me]);
		tex(U_IMG, 0, trail[now].tex);
		tex(U_A, 1, meter[me].tex);
		f1(U_DT, made ? 1.f : std::min(0.5f, 0.25f + turn));
		quad();
		me = 1 - me;
	}
	void halo(const Stage& s, int w, int h) {
		int bw = w, bh = h;
		for (Target& b : bloom) {
			bw = std::max(2, bw / 2);
			bh = std::max(2, bh / 2);
			make(b, bw, bh);
		}
		GLuint src = trail[now].tex;
		int sw = w, sh = h;
		for (int i = 0; i < 5; i++) {
			if (!use(PG_DOWN, s, bloom[i].w, bloom[i].h))
				return;
			into(bloom[i]);
			tex(U_IMG, 0, src);
			f2(U_PX, 1.f / sw, 1.f / sh);
			f1(U_FIRST, i == 0 ? 1.f : 0.f);
			quad();
			src = bloom[i].tex;
			sw = bloom[i].w;
			sh = bloom[i].h;
		}
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE);
		for (int i = 4; i > 0; i--) {
			if (!use(PG_UP, s, bloom[i - 1].w, bloom[i - 1].h))
				break;
			into(bloom[i - 1]);
			tex(U_IMG, 0, bloom[i].tex);
			f2(U_PX, 1.f / bloom[i].w, 1.f / bloom[i].h);
			quad();
		}
		glDisable(GL_BLEND);
	}
	void last(const Stage& s, GLuint out, int outW, int outH) {
		glBindFramebuffer(GL_FRAMEBUFFER, out);
		glViewport(0, 0, outW, outH);
		if (!use(PG_FINAL, s, outW, outH)) {
			glClear(GL_COLOR_BUFFER_BIT);
			return;
		}
		const float* v = s.k.v;
		tex(U_IMG, 0, trail[now].tex);
		tex(U_BLOOM, 1, bloom[0].tex);
		f2(U_PX, 1.f / std::max(1, drawnW), 1.f / std::max(1, drawnH));
		f1(U_GLOW, v[P_GLOW]);
		f1(U_RELIEF, v[P_RELIEF]);
		f1(U_CHROMA, v[P_CHROMA]);
		f1(U_GRAIN, v[P_GRAIN]);
		f1(U_VIGNET, 0.55f);
		f1(U_BRIGHT, s.mods.bright);
		f1(U_CONTRAST, v[P_CONTRAST]);
		f1(U_INVERT, clamp01(s.invert));
		f1(U_FLASH, s.flash);
		f1(U_NOIR, s.noir);
		f1(U_SEED, static_cast<float>(frames % 61));
		quad();
	}
};

}  // namespace luciole
