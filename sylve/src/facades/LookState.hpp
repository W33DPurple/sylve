#pragma once
// (2026-11-19, CERNES) The look a panel is drawn in, as the shared widgets
// (facade::text, the Push tag, the insert's label, the MOD labels, the editor)
// need to know it. A machine drawn in CERNES (facades/Look.hpp: FORET and
// CANOPEE in phase 1) sets it at the top of its widget's step(), draw() and
// drawLayer() and puts it back to CURRENT at the end: every other module is
// drawn as before, whatever was drawn just before it (UI thread only).
// (The maquette's three styles A / B / C were dropped for CERNES.)
#include "../plugin.hpp"

namespace look {

enum Style { CURRENT = 0, CERNES = 1, kStyles = 2 };

/// The colours and sizes the shared widgets take while a CERNES panel is drawn.
struct Chrome {
	NVGcolor tagInk = nvgRGB(0xF2, 0xB2, 0x3A);     // the PUSH tag (its outline and name)
	NVGcolor tagFill = nvgRGB(0x50, 0xE0, 0x60);    // the tag of the module that has the pads
	NVGcolor tagOnInk = nvgRGB(0x12, 0x12, 0x15);
	NVGcolor statusInk = nvgRGB(0xEE, 0xEE, 0xEB);  // the status line by the tag
	NVGcolor labelInk = nvgRGB(0xEE, 0xE0, 0xC8);   // the insert's label, the names under the MOD jacks
	NVGcolor labelDim = nvgRGBA(0, 0, 0, 0);        // clear: the ink, faint
	NVGcolor accent = nvgRGB(0xF2, 0x7E, 0x3A);     // the machine's resin (a lit ring, an output's rings)
	float labelSize = 10.f;                          // the insert's label, a MOD jack's target
};

struct State {
	int style = CURRENT;
	Chrome chrome;
};

inline State& state() {
	static State s;
	return s;
}
inline int current() { return state().style; }
inline bool styled() { return state().style != CURRENT; }
inline const Chrome& chrome() { return state().chrome; }

/// The face of the text: Nunito (the current look, a font of Rack), Barlow
/// Semi Condensed SemiBold (CERNES, shipped in res/fonts, OFL).
inline std::shared_ptr<window::Font> font(int style, bool medium = false) {
	if (style == CERNES)
		return APP->window->loadFont(asset::plugin(pluginInstance, medium ? "res/fonts/BarlowSemiCondensed-Medium.ttf" : "res/fonts/BarlowSemiCondensed-SemiBold.ttf"));
	return APP->window->loadFont(asset::system("res/fonts/Nunito-Bold.ttf"));
}

/// The rounding of a box in the editor: a little softer in CERNES.
inline float roundness() { return state().style == CERNES ? 1.5f : 1.f; }

}  // namespace look
