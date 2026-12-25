#pragma once
// What is under a point of the Push's top panel. The numbers are in
// PushLayout.hpp (generated from the measured reference); this file only
// reads them. Pure C++17, no Rack dependency (tests/test_push_layout.cpp), so
// the virtual Push on Core's panel and the grid on Session's panel hit-test
// with the same code the tests run.
#include "PushLayout.hpp"

#include <cmath>

namespace pushlayout {

/// Pad of the plugin's (row, col): row 0 is the bottom row, as on the device.
inline Box padBox(int row, int col) {
	return {kPadCx[col], kPadCy[row], kPadW, kPadH};
}

inline bool inBox(const Box& b, float x, float y) {
	return std::fabs(x - b.cx) <= b.w / 2 && std::fabs(y - b.cy) <= b.h / 2;
}

/// Inside the cap itself: its box, less the two corners an arrow key loses to
/// its point.
inline bool inCap(const ButtonCap& c, float x, float y) {
	if (!inBox(c.box, x, y))
		return false;
	float dx = std::fabs(x - c.box.cx), dy = std::fabs(y - c.box.cy);
	switch (c.point) {
		case Point::None: return true;
		case Point::Down: return y <= c.box.cy + c.box.h / 2 - dx;
		case Point::Up: return y >= c.box.cy - c.box.h / 2 + dx;
		case Point::Right: return x <= c.box.cx + c.box.w / 2 - dy;
		case Point::Left: return x >= c.box.cx - c.box.w / 2 + dy;
	}
	return true;
}

inline const ButtonCap* findButton(push::Button b) {
	for (const ButtonCap& c : kButtons)
		if (c.id == b)
			return &c;
	return nullptr;
}

inline const EncoderCap& encoderCap(push::Encoder e) {
	return kEncoders[static_cast<int>(e)];
}

/// Strip position of a point, 0 = the end near the player, 1 = the far end.
inline float stripValueAt(float y) {
	float v = 1.f - (y - (kStripTouch.cy - kStripTouch.h / 2)) / kStripTouch.h;
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

enum class Kind : uint8_t { None, Pad, Upper, Lower, Scene, Button, Encoder, Strip };

struct Hit {
	Kind kind = Kind::None;
	int a = 0;  // row / index
	int b = 0;  // col
	push::Button button = push::Button::None;
	push::Encoder encoder = push::Encoder::E1;
};

/// The control under (x, y), in millimetres from the device's top-left corner.
inline Hit hitTest(float x, float y) {
	Hit h;
	for (int r = 0; r < push::kPadRows; r++)
		for (int c = 0; c < push::kPadCols; c++)
			if (inBox(padBox(r, c), x, y)) {
				h.kind = Kind::Pad;
				h.a = r;
				h.b = c;
				return h;
			}
	for (int i = 0; i < push::kRowButtons; i++) {
		if (inBox(kUpper[i], x, y)) {
			h.kind = Kind::Upper;
			h.a = i;
			return h;
		}
		if (inBox(kLower[i], x, y)) {
			h.kind = Kind::Lower;
			h.a = i;
			return h;
		}
	}
	for (int i = 0; i < push::kSceneButtons; i++)
		if (inBox(kScene[i], x, y)) {
			h.kind = Kind::Scene;
			h.a = i;
			return h;
		}
	for (const ButtonCap& c : kButtons)
		if (inCap(c, x, y)) {
			h.kind = Kind::Button;
			h.button = c.id;
			return h;
		}
	for (const EncoderCap& e : kEncoders)
		if (std::hypot(x - e.cx, y - e.cy) <= e.r) {
			h.kind = Kind::Encoder;
			h.encoder = e.id;
			return h;
		}
	if (inBox(kStrip, x, y))
		h.kind = Kind::Strip;
	return h;
}

}  // namespace pushlayout
