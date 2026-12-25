#pragma once
// THE HOLD OF A SCENE BUTTON (2026-12-01), the same rule on every machine that
// stores what plays in the scene held (core::kSceneStoreSeconds). Pure C++17,
// no Rack dependency (tests/test_scene_hold.cpp).
//
// A scene held + another tapped chains them: let go too late, with nothing
// tapped, the hold used to store over a scene that held something else. Now:
//   an empty scene            what plays is stored there;
//   the scene edited          its settings are stored, its own notes stay;
//   another scene, filled     nothing changes; the display says how to
//                             replace it on purpose ("A2 FULL: Duplicate +
//                             A2 = copy").
// FILLED = something to lose: notes (hidden ones too), a sound or a setting
// stored, a chain that starts there. Each machine says it: sceneFilled().
// The panel follows it too: its hold, "Store what plays here" of its menus
// and its clicks that store (SC_HOLD). Only a menu's "Replace it with what
// plays" writes over a filled scene (SC_STORE; Undo brings it back).
#include "ScenePages.hpp"

#include <cstdio>

namespace core {

/// May the hold of a scene button store there? `edited`: the scene whose own
/// notes are edited (no copy of another scene's).
inline bool sceneHoldStores(bool edited, bool filled) { return edited || !filled; }

/// What the display says of a filled scene held (34 characters at most: the
/// right half of a line). `copies` false: Duplicate + that scene would copy
/// nothing there (the machine has no such gesture, or nothing to copy now).
struct SceneFullText {
	char text[40];
	explicit SceneFullText(int scene, bool copies = true) {
		const char* tag = session::sceneTag(scene);
		std::snprintf(text, sizeof(text), copies ? "%s FULL: Duplicate + %s = copy" : "%s FULL: Delete + %s, then hold", tag, tag);
	}
};

}  // namespace core
