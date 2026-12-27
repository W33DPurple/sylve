#pragma once
// An image of the graphics card read back as video wants it: NV12 (the light of each point, then the colours, one
// for four points, blue and red in turn), BT.709, 16-235, the first row at the top. The card turns it, and hands it
// over an image or two later: nobody waits for it. The thread of the window, its context current.
#ifndef GLEW_STATIC
#define GLEW_STATIC  // as window.hpp of Rack
#endif
#include <GL/glew.h>
#include <cstdint>
#include <logger.hpp>

struct Nv12 {
	static constexpr int kRing = 3;
	int w = 0, h = 0;
	size_t bytes() const { return size_t(w) * size_t(h) * 3 / 2; }

	/// `tex`: w x h, its first row at the bottom, read smooth. w a multiple of 4, h of 2. False: this card cannot.
	bool ask(GLuint tex, int w_, int h_) {
		if (bad_ || !tex || (!program_ && !make())) return false;
		if (w_ != w || h_ != h) size(w_, h_);
		if (bad_) return false;
		if (asked_ - taken_ >= kRing) taken_++;  // nobody took it
		GLint bound = 0, vp[4], used = 0, unit = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound), glGetIntegerv(GL_VIEWPORT, vp), glGetIntegerv(GL_CURRENT_PROGRAM, &used), glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
		for (GLenum e : {GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_STENCIL_TEST}) glDisable(e);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glMatrixMode(GL_PROJECTION), glLoadIdentity(), glMatrixMode(GL_MODELVIEW), glLoadIdentity();
		glBindFramebuffer(GL_FRAMEBUFFER, fbo_), glViewport(0, 0, w, h * 3 / 2);
		glUseProgram(program_);
		glActiveTexture(GL_TEXTURE0), glBindTexture(GL_TEXTURE_2D, tex);
		glUniform1i(uTex_, 0), glUniform2f(uSize_, float(w), float(h));
		glBegin(GL_QUADS), glVertex2f(-1.f, -1.f), glVertex2f(1.f, -1.f), glVertex2f(1.f, 1.f), glVertex2f(-1.f, 1.f), glEnd();
		glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo_[asked_ % kRing]);
		glPixelStorei(GL_PACK_ALIGNMENT, 1), glPixelStorei(GL_PACK_ROW_LENGTH, 0);
		glReadPixels(0, 0, w, h * 3 / 2, GL_RED, GL_UNSIGNED_BYTE, nullptr);
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
		glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
		glBindTexture(GL_TEXTURE_2D, 0), glActiveTexture(GLenum(unit)), glUseProgram(GLuint(used));
		glBindFramebuffer(GL_FRAMEBUFFER, GLuint(bound)), glViewport(vp[0], vp[1], vp[2], vp[3]);
		asked_++;
		return true;
	}
	/// The images asked for go to `to(const uint8_t*)`, in their order, but the `keep` last ones (still on their way).
	template <typename F> bool take(int keep, F&& to) {
		bool ok = true;
		for (; ok && asked_ - taken_ > keep; taken_++) {
			glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo_[taken_ % kRing]);
			if (const void* p = glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY)) to(static_cast<const uint8_t*>(p)), glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
			else ok = false;
		}
		glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
		return ok;
	}
	void clear() {
		if (program_) glDeleteProgram(program_);
		if (fbo_) glDeleteFramebuffers(1, &fbo_);
		if (tex_) glDeleteTextures(1, &tex_);
		if (pbo_[0]) glDeleteBuffers(kRing, pbo_);
		*this = Nv12();
	}

private:
	GLuint program_ = 0, tex_ = 0, fbo_ = 0, pbo_[kRing] = {};
	GLint uTex_ = -1, uSize_ = -1;
	int64_t asked_ = 0, taken_ = 0;
	bool bad_ = false;

	bool make() {
		static const char* const text = R"(#version 120
uniform sampler2D uTex;
uniform vec2 uSize;
void main() {
	vec2 p = gl_FragCoord.xy;
	float v;
	if (p.y < uSize.y) v = 0.0627451 + dot(texture2D(uTex, vec2(p.x, uSize.y - p.y) / uSize).rgb, vec3(0.182586, 0.614231, 0.062007));
	else {
		vec2 c = floor(vec2(p.x * 0.5, p.y - uSize.y)) * 2.0 + 1.0;  // where four points meet
		vec3 m = texture2D(uTex, vec2(c.x, uSize.y - c.y) / uSize).rgb;
		v = 0.5019608 + (mod(floor(p.x), 2.0) < 0.5 ? dot(m, vec3(-0.100644, -0.338572, 0.439216)) : dot(m, vec3(0.439216, -0.398942, -0.040274)));
	}
	gl_FragColor = vec4(v);
}
)";
		bad_ = true;
		if (!GLEW_VERSION_2_1 || !(GLEW_VERSION_3_0 || (GLEW_ARB_framebuffer_object && GLEW_ARB_texture_rg))) return WARN("Image: this graphics card cannot hand it over"), false;
		const GLuint s = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(s, 1, &text, nullptr), glCompileShader(s);
		program_ = glCreateProgram();
		glAttachShader(program_, s), glDeleteShader(s), glLinkProgram(program_);
		GLint good = 0;
		glGetProgramiv(program_, GL_LINK_STATUS, &good);
		if (!good) {
			char log[600] = {};
			glGetProgramInfoLog(program_, sizeof(log) - 1, nullptr, log);
			return WARN("Image: %s", log), false;
		}
		uTex_ = glGetUniformLocation(program_, "uTex"), uSize_ = glGetUniformLocation(program_, "uSize");
		glGenTextures(1, &tex_), glGenFramebuffers(1, &fbo_), glGenBuffers(kRing, pbo_);
		return bad_ = false, true;
	}
	void size(int w_, int h_) {
		w = w_, h = h_, asked_ = taken_ = 0;
		GLint bound = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
		glBindTexture(GL_TEXTURE_2D, tex_);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w, h * 3 / 2, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
		for (GLenum f : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, f, GL_NEAREST);
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_, 0);
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) bad_ = true, WARN("Image: this graphics card cannot hand it over at %d x %d", w, h);
		glBindFramebuffer(GL_FRAMEBUFFER, GLuint(bound));
		for (GLuint b : pbo_) glBindBuffer(GL_PIXEL_PACK_BUFFER, b), glBufferData(GL_PIXEL_PACK_BUFFER, GLsizeiptr(bytes()), nullptr, GL_STREAM_READ);
		glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	}
};
