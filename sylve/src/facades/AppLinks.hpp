#pragma once
// (app LIENS) Between the page of the links (app/ui/Liens.cpp) and the panels
// (facades/Editor.hpp): the source armed, what the marks of a control are.
// UI thread only.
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
	static AppLinks& get() {
		static AppLinks l;
		return l;
	}
};
}  // namespace facade
