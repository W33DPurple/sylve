#pragma once
// (app LIENS) Between the page of the links (app/ui/Liens.cpp) and the panels
// (facades/Editor.hpp): the source armed, what the marks of a control are.
// UI thread only.
#include <cstdint>
#include <nanovg.h>

namespace core { struct ModIn; }

namespace facade {
struct AppLinks {
	/// The source armed, as machine `mod` names it (core::ModSource); -1 = none
	/// armed, or that machine cannot have it.
	int (*armed)(const core::ModIn* mod) = nullptr;
	/// The route of `source` on `target` turned with the mouse.
	void (*turn)(core::ModIn* mod, int target, int source, float amount, bool going) = nullptr;
	/// The colour of a source.
	NVGcolor (*ink)(const core::ModIn* mod, int source) = nullptr;
	/// A mark clicked: the links of that control.
	void (*open)(const core::ModIn* mod, int target) = nullptr;
	/// What a button of a panel did besides (core::EditorLink::says), at the foot of the window.
	void (*say)(const char* text) = nullptr;
	/// The setting of a panel's table the mouse turned last (core::ModTarget::autoId, -1 = it has
	/// none), for the LEARN of the macros and of the XL; `turns` counts.
	int turned = -1;
	unsigned turns = 0;
	/// A setting of the panel of machine `module` (its autoId) set with the mouse, `was` before, in its own units:
	/// the arrangement keeps it (app/ui/Arrangement.cpp).
	void (*touch)(int64_t module, int setting, float was) = nullptr;
	/// The LIVE encoder `slot` (0..7) of a panel turned with the mouse (app/host/Control.hpp).
	void (*live)(int slot) = nullptr;
	/// "Learn a MIDI knob" on a setting of machine `module`, as `touch` names it.
	void (*learn)(int64_t module, int setting) = nullptr;
	/// "Find a sound" for machine `module` (app/ui/Finder.cpp).
	void (*find)(int64_t module) = nullptr;
	static AppLinks& get() {
		static AppLinks l;
		return l;
	}
};
}  // namespace facade
