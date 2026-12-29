#pragma once
// (28/12) The notes of the rack's mood by their names, for the menu of a step: "Eb2", its degree in small beside it.
// The degrees alone ("3") said nothing to who does not count them.
#include "../core/ChordName.hpp"
#include "../core/Shared.hpp"
#include "../theory/Theory.hpp"

namespace facade {

inline const theory::Scale& moodNow() { return theory::mood(core::Registry::get().transport.mood.load(std::memory_order_relaxed)); }
inline int rootNow() { return core::Registry::get().transport.root.load(std::memory_order_relaxed); }
/// The mood is written with flats ("Eb", not "D#"), as CANOPEE names its chords.
inline bool flatsNow() { return core::scaleFlats(moodNow().semis, moodNow().size, rootNow()); }
/// "Eb2": semitones from C4 (C4 = 0).
inline std::string pitchText(int semis) {
	return string::f("%s%d", core::pitchName(semis, flatsNow()), 4 + theory::floorDiv(semis, 12));
}
/// Degree `d` (0 = the root), in small on the right of its name.
inline std::string degreeText(int d) { return d == 0 ? std::string("root") : string::f("degree %d", d + 1); }

}  // namespace facade
