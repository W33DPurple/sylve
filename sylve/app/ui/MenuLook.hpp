// How Rack's menus look in the application: rows a mouse finds at once (26 px, letters of 15). Used by our
// versions of MenuItem.cpp, MenuLabel.cpp and MenuEntry.cpp (app/outils/generer.py).
#pragma once
#include <blendish.h>
#include <context.hpp>
#include <window/Window.hpp>
#include <cmath>

namespace menulook {

constexpr float kRow = 26.f;
constexpr float kFont = 15.f;

/// blendish hangs its letters under the top of the row, for a row of 21 and letters of 13.
inline float down(float h) { return h / 2.f - 9.f; }

/// bndLabelWidth(), with our letters.
inline float width(NVGcontext* vg, const char* text) {
	if (!text || !APP->window->uiFont) return 16.f;
	float b[4] = {};
	nvgSave(vg);
	nvgFontFaceId(vg, APP->window->uiFont->handle), nvgFontSize(vg, kFont), nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
	nvgTextBoxBounds(vg, 1, 1, INFINITY, text, NULL, b);
	nvgRestore(vg);
	return std::ceil(16.f + b[2]);
}

}  // namespace menulook
