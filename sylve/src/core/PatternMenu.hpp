#pragma once
// (souris) "Copy pattern", "Paste pattern", "Double pattern", "Clear pattern" (core/PatternClip.hpp): the
// menu of the button PATTERN (facades/PatternButton.hpp) and the last lines of the menu of a scene.
#include "../plugin.hpp"
#include "Instrument.hpp"

#include <cstring>
#include <string>

namespace patternmenu {

/// `what`: "pattern", or "only track 3 HAT".
inline void lines(ui::Menu* menu, Instrument* inst, int scene, int track, const std::string& what, bool whole) {
	menu->addChild(createMenuItem("Copy " + what, "", [=]() { inst->askPattern(core::PT_COPY, scene, track); }));
	const int steps = inst->patternCopied(track >= 0);
	menu->addChild(createMenuItem("Paste " + what, steps > 0 ? string::f("%d steps", steps) : std::string(core::kPatternEmpty),
	                              [=]() { inst->askPattern(core::PT_PASTE, scene, track); }, steps <= 0));
	menu->addChild(createMenuItem("Double " + what + (whole ? " (same notes, twice as long)" : ""), "", [=]() { inst->askPattern(core::PT_DOUBLE, scene, track); }));
	menu->addChild(createMenuItem("Clear " + what, whole ? "the sound stays" : "", [=]() { inst->askPattern(core::PT_CLEAR, scene, track); }));
}

/// The pattern of `scene` (-1 = the one whose steps are shown), then its track shown alone on a machine of tracks.
inline void append(ui::Menu* menu, Instrument* inst, int scene = -1) {
	if (!menu || !inst || !(inst->patternCan() & core::PC_PATTERN))
		return;
	lines(menu, inst, scene, -1, "pattern", true);
	const int track = inst->patternTrack();
	if ((inst->patternCan() & core::PC_TRACK) && track >= 0) {
		char name[32] = {};
		inst->patternTrackName(track, name, sizeof(name));
		menu->addChild(new ui::MenuSeparator);
		lines(menu, inst, scene, track, std::string("only ") + name, false);
	}
	// The notes another machine gave (core/StepClip.hpp): into the steps shown.
	int64_t from = -1;
	int len = 0;
	char source[12] = {}, own[12] = {};
	core::clipName(inst->pushName(), own, sizeof(own));
	if (scene < 0 && inst->stepsHas() && core::stepBoard().peek(from, len, source, sizeof(source)) && std::strcmp(source, own)) {
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuItem(string::f("Paste steps from %s (%d)", source, len), "", [=]() { inst->stepClipAsk.store(2, std::memory_order_release); }));
	}
}
/// The menu of the button.
inline void open(Instrument* inst) {
	if (!inst || !(inst->patternCan() & core::PC_PATTERN))
		return;
	ui::Menu* menu = createMenu();
	menu->addChild(createMenuLabel("The whole pattern"));
	append(menu, inst);
}

}  // namespace patternmenu
