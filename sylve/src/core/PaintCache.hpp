#pragma once
// (2026-11-19, réanalyse 4, perf) When a panel's drawing must be done again.
// Pure C++17, no Rack header (tested in tests/test_perf_r4.cpp).
//
// Rack calls draw() on every widget of every module on screen at each frame
// (60 times a second), unless the widget sits in a framebuffer that is only
// rendered again when it is marked dirty. The big drawings that change rarely
// (the editor of each machine: 30 to 60 cells of text and arcs; the virtual
// Push of Core: 64 pads, 120 buttons, the display) go into a framebuffer, and
// each frame their widget sums up what the drawing reads into a signature
// (PaintSig). The framebuffer is drawn again when the signature changes, or
// after `maxAge` seconds for what the signature does not see (PaintGate).
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../push/Push1.hpp"

namespace core {

/// FNV-1a over what a drawing reads.
struct PaintSig {
	uint32_t h = 2166136261u;
	void add(uint32_t v) { h = (h ^ v) * 16777619u; }
	void addInt(int v) { add(static_cast<uint32_t>(v)); }
	void addBool(bool v) { add(v ? 0x9E37u : 0x79B9u); }
	void addFloat(float f) {
		uint32_t b;
		std::memcpy(&b, &f, sizeof(b));
		add(b);
	}
	void addText(const char* s) {
		for (; s && *s; s++)
			add(static_cast<uint8_t>(*s));
		add(0xFFu);
	}
	/// (r4 perf, screens) A block of memory as it is now (a struct of atomics the
	/// audio thread publishes, a widget's own fields), four bytes at a time.
	void addBytes(const void* p, size_t n) {
		const unsigned char* b = static_cast<const unsigned char*>(p);
		size_t i = 0;
		for (; i + 4 <= n; i += 4) {
			uint32_t w;
			std::memcpy(&w, b + i, 4);
			add(w);
		}
		for (; i < n; i++)
			add(b[i]);
	}
	/// A blink as the drawing times it: true in the first half of each `period`.
	void addBlink(double t, double period) { addBool(std::fmod(t, period) < 0.5 * period); }
};

/// Paint again when the signature moved, or `maxAge` seconds after the last
/// paint (a safety net for what the signature leaves out), or when forced.
/// `paints` / `frames`: how often it paints (the measure of the saving).
/// (r4 perf, screens) `minGap` > 0: not twice within minGap seconds (an
/// oscilloscope at 30 Hz: minGap 1/30); a change in between is painted when the
/// gap is over, never lost.
struct PaintGate {
	uint32_t last = 0;
	bool first = true;
	bool pending = false;
	float age = 0.f;
	float maxAge = 0.5f;  // (2026-11-20, perf GPU, 2) 0.25 s before: half the paints of a still screen
	float minGap = 0.f;
	uint64_t paints = 0, frames = 0;
	bool due(uint32_t sig, float dt, bool force = false) {
		frames++;
		age += dt > 0.f ? dt : 0.f;
		if (sig != last) {
			pending = true;
			last = sig;
		}
		bool d = first || force || age >= maxAge || (pending && age >= minGap);
		if (d) {
			first = false;
			pending = false;
			age = 0.f;
			paints++;
		}
		return d;
	}
};

/// What the virtual Push draws from the surface at time `t` (seconds), the
/// blinks as PushDraw.cpp times them (ledLevel: 2 Hz / 1 Hz; a pad's blink:
/// half its period). A pulse of a pad fades at every frame: `animating`.
inline void pushSurfaceSig(const push::PushSurface& s, double t, PaintSig& g, bool& animating) {
	using push::Led;
	using push::PadAnim;
	bool blink = false;
	auto led = [&](Led l) {
		g.add(static_cast<uint32_t>(l));
		blink = blink || l == Led::DimBlinkSlow || l == Led::DimBlinkFast || l == Led::FullBlinkSlow || l == Led::Blink;
	};
	for (int r = 0; r < push::kPadRows; r++)
		for (int c = 0; c < push::kPadCols; c++) {
			const push::PadState& p = s.pad(r, c);
			g.add(static_cast<uint32_t>(p.color) | static_cast<uint32_t>(p.anim) << 8 | static_cast<uint32_t>(p.color2) << 16);
			uint8_t a = static_cast<uint8_t>(p.anim);
			if (a >= static_cast<uint8_t>(PadAnim::PulseFast) && a <= static_cast<uint8_t>(PadAnim::PulseTwoBeats) && p.color != p.color2)
				animating = true;
			else if (a >= static_cast<uint8_t>(PadAnim::BlinkFast) && a <= static_cast<uint8_t>(PadAnim::BlinkTwoBeats)) {
				static const double kHalf[5] = {0.125, 0.1875, 0.25, 0.5, 1.0};
				g.add(static_cast<uint32_t>(static_cast<int64_t>(std::floor(t / kHalf[a - static_cast<uint8_t>(PadAnim::BlinkFast)]))));
			}
		}
	for (int i = 0; i < push::kRowButtons; i++) {
		g.add(static_cast<uint32_t>(s.upper(i).color)), led(s.upper(i).led);
		g.add(static_cast<uint32_t>(s.lower(i).color)), led(s.lower(i).led);
	}
	for (int i = 0; i < push::kSceneButtons; i++)
		g.add(static_cast<uint32_t>(s.scene(i).color)), led(s.scene(i).led);
	for (int i = 0; i < push::kButtonCount; i++)
		led(s.button(push::kAllButtons[i]));
	for (int l = 0; l < push::kDisplayLines; l++) {
		const char* line = s.line(l);
		for (int i = 0; i < push::kDisplayWidth; i++)
			g.add(static_cast<uint8_t>(line[i]));
	}
	if (blink) {
		g.add(static_cast<uint32_t>(static_cast<int64_t>(std::floor(t / 0.25))));
		g.add(static_cast<uint32_t>(static_cast<int64_t>(std::floor(t / 0.5))));
	}
}

}  // namespace core
